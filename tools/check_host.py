"""在暫存目錄建置一般主機程式並輸出 JSON 測試報告。"""
import argparse
import json
import platform
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--pe", type=Path, help="僅供唯讀解析的 x64 Console PE")
    args = parser.parse_args()
    rows = []

    def run(name, command, smoke=False):
        try:
            result = subprocess.run(command, capture_output=True, timeout=45, cwd=root)
            output = result.stdout.decode(errors="replace")
            ok = result.returncode == 0
            if smoke:
                lines = output.splitlines()
                ok = ok and "mode=host-diagnostic" in lines and "status=OK" in lines
                ok = ok and "argument_count=2" in lines and b"CANARY_HOST" not in result.stdout + result.stderr
            detail = output if ok else (output + result.stderr.decode(errors="replace"))
        except (OSError, subprocess.TimeoutExpired) as exc:
            ok, detail = False, str(exc)
        rows.append(dict(test=name, status="PASS" if ok else "FAIL", detail=detail[:4096]))
        return ok

    run("compiler", [args.cc, "--version"])
    with tempfile.TemporaryDirectory() as folder:
        for mode, flags in [("Debug", ["-O0", "-g"]), ("Release", ["-Os", "-DNDEBUG"])]:
            for name, source in [("unit", "tests/test_core.c"), ("host", "src/host/main.c")]:
                exe = str(Path(folder) / (name + ".exe"))
                label = mode + "/" + name
                if run(label + "/build", [args.cc, "-std=c11", "-Wall", "-Wextra", "-Wpedantic",
                                          "-Werror", *flags, "-Iinclude", "src/core/core.c",
                                          source, "-o", exe]):
                    run(label, [exe] + (["CANARY_HOST"] if name == "host" else []), name == "host")
                else:
                    rows.append(dict(test=label, status="SKIP", detail="建置失敗"))
    run("pe_invalid", [sys.executable, "-B", "tests/test_pe_invalid.py"])
    run("wpbt_header", [sys.executable, "-B", "tests/test_wpbt_header.py"])
    if args.pe:
        run("pe_console", [sys.executable, "-B", "tests/test_inspect.py", str(args.pe.resolve())])
    else:
        rows.append(dict(test="pe_console", status="SKIP", detail="未指定 --pe"))
    print(json.dumps(dict(host=platform.system(), tests=rows), ensure_ascii=True, indent=2))
    return int(any(row["status"] == "FAIL" for row in rows))


if __name__ == "__main__":
    sys.exit(main())
