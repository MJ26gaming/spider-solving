"""CMA-ES over the 72 evaluation weights. Uses only the 'train' dataset.

Objective: solve rate of one beam pass at a small fixed width, on a fresh block of training
deals each generation (common random numbers within a generation).
"""
import argparse
import math
import pathlib
import re
import subprocess
import time

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[2]


def read(path):
    text = re.sub(r"#.*", "", pathlib.Path(path).read_text())
    return np.array([int(t) for t in re.findall(r"-?\d+", text)], float)


def write(path, w, note=""):
    rows = np.rint(w).astype(int).reshape(3, -1)
    pathlib.Path(path).write_text(f"# {note}\n" + "\n".join(" ".join(map(str, r)) for r in rows) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--init", default=str(ROOT / "core/src/default_weights.inc"))
    ap.add_argument("--out", required=True)
    ap.add_argument("--width", type=int, default=40)
    ap.add_argument("--deals", type=int, default=800)
    ap.add_argument("--minutes", type=float, default=30)
    ap.add_argument("--sigma", type=float, default=0.25)
    ap.add_argument("--pop", type=int, default=20)
    ap.add_argument("--threads", type=int, default=8)
    ap.add_argument("--start", type=int, default=0, help="first training index")
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--spider", default=str(ROOT / "build/spider"))
    ap.add_argument("--gpu", help="path of gpubeam; evaluate on the GPU instead")
    a = ap.parse_args()
    rng = np.random.default_rng(a.seed)
    base = read(a.init)
    scale = np.maximum(np.abs(base), 10.0)
    n = len(base)
    tmp = pathlib.Path(a.out).with_suffix(".cand")

    def rate(x, start):
        write(tmp, base + scale * x)
        if a.gpu:
            deals = subprocess.run([a.spider, "generate", "--dataset", "train", "--start", str(start), "--count", str(a.deals)],
                                   capture_output=True, text=True, check=True).stdout
            err = subprocess.run([a.gpu, "--width", str(a.width), "--slots", str(a.deals), "--weights", str(tmp)], input=deals,
                                 capture_output=True, text=True, check=True).stderr
            return float(re.search(r"rate=([\d.]+)", err)[1])
        out = subprocess.run([a.spider, "bench", "--dataset", "train", "--start", str(start), "--count", str(a.deals),
                              "--threads", str(a.threads), "--algo", "beam", "--width", str(a.width), "--seconds", "20",
                              "--weights", str(tmp)], capture_output=True, text=True, check=True).stdout
        return float(re.search(r"rate=([\d.]+)", out)[1])

    lam, mu = a.pop, a.pop // 2
    w = np.log(mu + 0.5) - np.log(np.arange(1, mu + 1))
    w /= w.sum()
    mueff = 1 / (w**2).sum()
    cs, ds = (mueff + 2) / (n + mueff + 5), 1 + 2 * max(0, math.sqrt((mueff - 1) / (n + 1)) - 1)
    ds += cs
    cc = (4 + mueff / n) / (n + 4 + 2 * mueff / n)
    sep = (n + 2) / 3  # separable CMA: diagonal covariance learns faster at this budget
    c1 = min(1, sep * 2 / ((n + 1.3) ** 2 + mueff))
    cmu = min(1 - c1, sep * 2 * (mueff - 2 + 1 / mueff) / ((n + 2) ** 2 + mueff))
    chi = math.sqrt(n) * (1 - 1 / (4 * n) + 1 / (21 * n * n))
    m, C, ps, pc, sigma = np.zeros(n), np.ones(n), np.zeros(n), np.zeros(n), a.sigma
    t0, gen = time.time(), 0
    while time.time() - t0 < a.minutes * 60:
        start = a.start + gen * a.deals
        z = rng.standard_normal((lam, n))
        y = z * np.sqrt(C)
        f = np.array([rate(m + sigma * yi, start) for yi in y])
        best = np.argsort(-f, kind="stable")[:mu]
        yw = w @ y[best]
        m = m + sigma * yw
        ps = (1 - cs) * ps + math.sqrt(cs * (2 - cs) * mueff) * yw / np.sqrt(C)
        h = np.linalg.norm(ps) / math.sqrt(1 - (1 - cs) ** (2 * (gen + 1))) < (1.4 + 2 / (n + 1)) * chi
        pc = (1 - cc) * pc + h * math.sqrt(cc * (2 - cc) * mueff) * yw
        C = (1 - c1 - cmu) * C + c1 * pc**2 + cmu * (w @ y[best] ** 2)
        sigma *= math.exp(cs / ds * (np.linalg.norm(ps) / chi - 1))
        gen += 1
        write(a.out, base + scale * m, f"width={a.width} gen={gen} popmean={f.mean():.4f} popbest={f.max():.4f} sigma={sigma:.3f}")
        print(f"gen {gen} t={time.time() - t0:.0f}s mean={f.mean():.4f} best={f.max():.4f} sigma={sigma:.4f}", flush=True)


if __name__ == "__main__":
    main()
