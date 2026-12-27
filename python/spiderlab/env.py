"""Write docs/environment.json: a manifest of the machine and toolchain."""
import json
import pathlib
import platform
import subprocess

from .db import ROOT


def sh(c):
    r = subprocess.run(c, shell=True, capture_output=True, text=True)
    return r.stdout.strip() or None


if __name__ == "__main__":
    m = {
        "cpu": sh("lscpu | sed -n 's/^Model name: *//p'"), "threads": sh("nproc"), "memory_kib": sh("awk '/MemTotal/{print $2}' /proc/meminfo"),
        "kernel": platform.release(), "os": sh(". /etc/os-release; echo $PRETTY_NAME"), "governor": sh("cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor"),
        "gpu": sh("rocminfo | sed -n 's/^ *Marketing Name: *//p' | tail -1"), "gpu_isa": sh("rocminfo | grep -o 'gfx[0-9]*' | head -1"),
        "gcc": sh("g++ --version | head -1"), "clang": sh("clang++ --version | head -1"), "cmake": sh("cmake --version | head -1"), "ninja": sh("ninja --version"),
        "hip": sh("hipconfig --version || /opt/rocm/bin/hipconfig --version"), "rocm_core": sh("pacman -Q rocm-core"), "vulkan_driver": sh("pacman -Q vulkan-radeon"),
        "python": platform.python_version(), "sqlite": sh("sqlite3 --version | cut -d' ' -f1"), "gtest": sh("pacman -Q gtest"),
        "energy_counters_readable": sh("test -r /sys/class/powercap/intel-rapl:0/energy_uj && echo yes || echo no"),
    }
    (ROOT / "docs/environment.json").write_text(json.dumps(m, indent=1) + "\n")
    print(json.dumps(m, indent=1))
