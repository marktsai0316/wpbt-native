"""只使用本機指定的既有測試檔及記憶體中的截斷資料。"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from inspect_pe import inspect

data = Path(sys.argv[1]).read_bytes()
report = inspect(data)
if report["format"] != "PE32+" or report["subsystem"] != "Console":
    raise AssertionError("需提供 x64 Console 測試檔")
if report["machine"] != "0x8664" or not report["executable_section"]:
    raise AssertionError("架構或入口區段不符")
for invalid in (b"", b"invalid", data[:2], data[:63], data[:128], data[:512]):
    try:
        inspect(invalid)
    except ValueError:
        continue
    raise AssertionError("未拒絕異常輸入")
print("PASS: x64 Console + 6 invalid inputs")
