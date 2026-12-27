"""Mutation test of the impossibility rules: each deliberately unsound variant must be caught by `audit reduced`.

Variants marked equivalent change nothing, so they must pass. Suppose unmoved stock card a (rank r) really lies directly on card g
of rank r+1. Every other moved card of rank r then rests elsewhere, so a may be marked as moved on its own: g is an available
destination for it. Letting a travel only as part of a group is therefore redundant in both rules. The shipped code keeps the
extra branch: it only makes the rules more permissive, which is the safe direction.
Optional argument: only run variants whose name contains it."""
import pathlib
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = pathlib.Path(__file__).resolve().parents[1]
M = [
    ("equivalent (must pass): stuck, a gap above a stock card can never be filled", "stuck.hpp", "return (suitRanks[suitOf(x)] & gap) == gap;", "return false;"),
    ("stuck: ignore runs completed on a king", "stuck.hpp", "if ((suitRanks[suitOf(x)] & need) == need) return false;", ""),
    ("stuck: moved cards are not destinations", "stuck.hpp", "std::uint32_t avail = movedRanks;", "std::uint32_t avail = 0;"),
    ("stuck: riding cards of the king's run must also be movable", "stuck.hpp", "(1u << lowest) - 2", "(1u << NR) - 2"),
    ("stuck: stock is ignored", "stuck.hpp", "stage <= rows", "stage <= 0"),
    ("stuck: no suited groups", "stuck.hpp", "if (rankOf(a) == rankOf(x) - 1) return true;", "if (rankOf(a) == rankOf(x) - 1) return false;"),
    ("capacity: one landing place too few", "capacity.hpp", "if (moved[rankOf(x)] + 1 > avail[rankOf(x) + 1]) continue;", "if (moved[rankOf(x)] + 2 > avail[rankOf(x) + 1]) continue;"),
    ("capacity: strict count in the filter", "capacity.hpp", "moved[r] <= avail[r + 1]", "(moved[r] < avail[r + 1] || !moved[r])"),
    ("capacity: load on a group can never travel with it", "capacity.hpp", "!(suited[suitOf(x)] >> (low - 1) & 1) && ", ""),
    ("capacity: unmoved stock cards are not destinations", "capacity.hpp", "if (k.col[c] >> (8 + q) & 1) ++avail[rankOf(stockCard(q, c))]; else", "if (!(k.col[c] >> (8 + q) & 1))"),
    ("capacity: ignore runs completed on a king", "capacity.hpp", "if ((suited[suitOf(x)] & need) == need) return out;", ""),
    ("equivalent (must pass): capacity, a gap above a stock card can never be filled", "capacity.hpp", "if ((suited[suitOf(x)] & gap) != gap) break;", "break;"),
    ("equivalent (must pass): capacity, unmoved stock cards never travel in a group", "capacity.hpp", "if (rankOf(above) != rankOf(x) - 1) {", "if (aboveStock || rankOf(above) != rankOf(x) - 1) { if (aboveStock) break;"),
    ("chain: one landing place too few for stock cards", "chain.hpp", "act[r] + 1 <= act[r + 1] + base[r + 1]", "act[r] + 2 <= act[r + 1] + base[r + 1]"),
    ("chain: one landing place too few for tableau cards", "chain.hpp", "if (act[r] + 1 > act[r + 1] + base[r + 1]) continue;", "if (act[r] + 2 > act[r + 1] + base[r + 1]) continue;"),
    ("chain: ignore that a stock card may lie on the next rank already", "chain.hpp", "under == r + 1 || ", ""),
    ("chain: load on a stock card can never travel with it", "chain.hpp", " || (suited[suitOf(x)] >> (r - 1) & 1);", ";"),
    ("chain: load on a tableau group can never travel with it", "chain.hpp", "!(suited[suitOf(x)] >> (low - 1) & 1) && ", ""),
    ("chain: only one arrangement at each deal", "chain.hpp", "if (!go) return false;", "return go;"),
    ("chain: ignore runs completed on a tableau king", "chain.hpp", "if ((suited[suitOf(x)] & need) == need) return out; break;", "break;"),
    ("chain: ignore runs completed on a stock king", "chain.hpp", "== (1u << NR) - 2) return out; continue;", "== (1u << NR) - 2) {} continue;"),
    ("none (control, must pass)", "stuck.hpp", "return true;\n}\n}", "return true;\n}\n}"),
]


def run(m):
    name, file, old, new = m
    with tempfile.TemporaryDirectory() as t:
        inc = pathlib.Path(t) / "include"
        shutil.copytree(ROOT / "core/include", inc)
        f = inc / "spider" / file
        s = f.read_text()
        assert s.count(old) == 1, name
        f.write_text(s.replace(old, new))
        subprocess.run(["g++", "-O2", "-std=c++23", f"-I{inc}", str(ROOT / "audit/audit.cpp"), str(ROOT / "build/libspidercore.a"), "-o", t + "/a"], check=True, capture_output=True)
        r = subprocess.run([t + "/a", "reduced", "25", "1", "7"], capture_output=True, text=True)
        return name, r.returncode


if __name__ == "__main__":
    ok = True
    with ThreadPoolExecutor(8) as ex:
        for name, code in ex.map(run, [m for m in M if len(sys.argv) < 2 or sys.argv[1] in m[0]]):
            good = (code == 1) != name.startswith(("none", "equivalent"))
            ok &= good and code in (0, 1)
            print(("caught  " if code == 1 else "passed  ") + ("" if good else "UNEXPECTED ") + name, flush=True)
    sys.exit(not ok)
