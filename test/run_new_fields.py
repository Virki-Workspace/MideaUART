"""Build and run the new-field parser tests (msmart-ng sample frames) without an attached appliance."""
import argparse
import os
from pathlib import Path
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", nargs="+", default=["c++"],
                        help="Compiler command, e.g. --compiler zig c++")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    build = root / ".pio" / "new-fields"
    build.mkdir(parents=True, exist_ok=True)
    executable = build / ("new-fields.exe" if sys.platform == "win32" else "new-fields")
    subprocess.run([
        *args.compiler, "-std=c++20", "-O0", "-g", "-UNDEBUG",
        # SANITIZE=1 adds AddressSanitizer and UndefinedBehaviorSanitizer (as test/parser/run.sh does).
        *(["-fsanitize=address,undefined", "-fno-omit-frame-pointer"] if os.environ.get("SANITIZE") == "1" else []),
        "-DARDUINO", "-DARDUINO_ARCH_ESP8266",
        "-Itest/stubs", "-Iinclude", "test/new_fields.cpp",
        *[str(p.relative_to(root)) for p in sorted((root / "src").rglob("*.cpp"))],
        "-o", str(executable),
    ], cwd=root, check=True)
    subprocess.run([str(executable)], cwd=root, check=True)


if __name__ == "__main__":
    main()
