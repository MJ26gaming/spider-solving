"""Memory of every project process together, from the kernel's own accounting.

Start project work with `systemd-run --user --slice=spider.slice --scope ...`; the slice then holds the total, its peak, and a hard limit
(`systemctl --user set-property --runtime spider.slice MemoryMax=24G MemorySwapMax=0`, gone after logout; no system files change).
    python -m spiderlab.slicemem OUT.csv [seconds]
Columns: anon is what programs allocated; current also counts file cache the kernel can drop; peak is the highest current since the slice started."""
import csv
import glob
import os
import sys
import time

SLICE = f"/sys/fs/cgroup/user.slice/user-{os.getuid()}.slice/user@{os.getuid()}.service/spider.slice"


def sample(path=SLICE):
    stat = dict(l.split() for l in open(path + "/memory.stat"))
    events = dict(l.split() for l in open(path + "/memory.events"))
    vram = next(iter(glob.glob("/sys/class/drm/card*/device/mem_info_vram_used")), None)
    busy = next(iter(glob.glob("/sys/class/drm/card*/device/gpu_busy_percent")), None)
    power = next(iter(glob.glob("/sys/class/drm/card*/device/hwmon/hwmon*/power1_average")), None)
    g = 2**30
    return {"unix": round(time.time(), 1), "anon_gib": round(int(stat["anon"]) / g, 3), "current_gib": round(int(open(path + "/memory.current").read()) / g, 3),
            "peak_gib": round(int(open(path + "/memory.peak").read()) / g, 3), "limit": open(path + "/memory.max").read().strip(), "oom_kills": int(events["oom_kill"]),
            "cpu_seconds": round(int(open(path + "/cpu.stat").readline().split()[1]) / 1e6, 1),
            "vram_gib": round(int(open(vram).read()) / g, 2) if vram else None, "gpu_percent": int(open(busy).read()) if busy else None,
            "gpu_watts": int(open(power).read()) / 1e6 if power else None}


if __name__ == "__main__":
    with open(sys.argv[1], "a", newline="") as f:
        w = None
        while True:
            try:
                s = sample()
            except OSError:  # slice not active
                s = None
            if s:
                if w is None:
                    w = csv.DictWriter(f, s)
                    if f.tell() == 0:
                        w.writeheader()
                w.writerow(s)
                f.flush()
            time.sleep(float(sys.argv[2]) if len(sys.argv) > 2 else 5)
