"""Run from any directory. Captures command, version, output and exit status."""
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
BUILD = ROOT / "build"
BUILD.mkdir(exist_ok=True)
OUT = ROOT / "examples"
OUT.mkdir(exist_ok=True)
lines = []

def execute(args):
    command = [str(arg) for arg in args]
    display = ["python" if item == sys.executable else item for item in command]
    lines.append("$ " + shlex.join(display))
    result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            encoding="utf8", errors="replace")
    lines.extend([result.stdout.rstrip(), f"exit={result.returncode}"])
    if result.returncode:
        raise RuntimeError(f"{display[0]} exited with status {result.returncode}")

def linux(tool, *args):
    if shutil.which(tool):
        return [tool, *args]
    if os.name == "nt" and shutil.which("wsl"):
        return ["wsl", "-d", os.getenv("ECE_WSL_DISTRO", "ECEPortfolioLab"), "--", tool, *args]
    raise RuntimeError(f"Install {tool} or set ECE_WSL_DISTRO")

def main():
    execute([sys.executable, "--version"])
    execute(["g++", "--version"])
    target = BUILD / ("checks.exe" if os.name == "nt" else "checks")
    execute(["g++", "-std=c++17", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
             "-Isrc", "tests/scenarios.cpp", "-o", target])
    execute([target])

if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        lines.append(f"FAIL {error}")
        status = 1
    else:
        status = 0
    record = "\n".join(lines) + "\n"
    record = record.replace(str(ROOT), ".").replace(sys.executable, "python")
    (ROOT / "logs").mkdir(exist_ok=True)
    (ROOT / "logs/verification.txt").write_text(record, encoding="utf8")
    print(record)
    sys.exit(status)
