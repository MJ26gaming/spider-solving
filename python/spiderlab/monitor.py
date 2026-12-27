"""Append a hardware sample every few seconds to a CSV: utilisation, memory, GPU board power. python -m spiderlab.monitor OUT.csv"""
import csv
import glob
import os
import sys
import time

from .dashboard import resources

if __name__ == "__main__":
    power = next(iter(glob.glob("/sys/class/drm/card*/device/hwmon/hwmon*/power1_average")), None)
    with open(sys.argv[1], "a", newline="") as f:
        w = csv.writer(f)
        if f.tell() == 0:
            w.writerow(["unix", "cpu_percent", "mem_used_gib", "gpu_percent", "vram_used_gib", "gpu_watts", "solver_rss_gib", "db_bytes"])
        while True:
            r = resources()
            rss = 0
            for p in glob.glob("/proc/[0-9]*/comm"):
                try:
                    if open(p).read().strip() == "gpubeam":
                        rss += int(open(p.replace("comm", "statm")).read().split()[1]) * os.sysconf("SC_PAGE_SIZE")
                except OSError:
                    pass
            d = sys.argv[2] if len(sys.argv) > 2 else "data/spider.db"
            w.writerow([round(time.time(), 1), r["cpu_percent"], r["mem_used_gib"], r.get("gpu_percent"), r.get("vram_used_gib"),
                        int(open(power).read()) / 1e6 if power else None, round(rss / 2**30, 3), sum(os.path.getsize(x) for x in glob.glob(d + "*"))])
            f.flush()
            time.sleep(5)
