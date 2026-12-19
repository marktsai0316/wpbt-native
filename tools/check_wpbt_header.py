"""唯讀檢查 WPBT 的 ACPI 共用標頭，不解析或執行 Binary。"""
import argparse
import json
from pathlib import Path
import sys

HEADER_SIZE = 36
MAX_SIZE = 1024 * 1024


def inspect_header(data):
    if len(data) < HEADER_SIZE or len(data) > MAX_SIZE:
        raise ValueError("ACPI 標頭或資料長度不符")
    if data[:4] != b"WPBT":
        raise ValueError("不是 WPBT 表格")
    length = int.from_bytes(data[4:8], "little")
    if length < HEADER_SIZE or length != len(data):
        raise ValueError("ACPI Length 不符")
    if sum(data) & 255:
        raise ValueError("ACPI Checksum 不符")
    # 只回報標頭資料；不輸出表格原始內容或實體位置。
    return {"signature": "WPBT", "length": length, "revision": data[8],
            "checksum_valid": True, "status": "ACPI_HEADER_VALID",
            "wpbt_payload_validated": False}


def query_windows():
    if sys.platform != "win32":
        raise OSError("目前不是 Windows，請使用 --file 指定既有表格")
    import ctypes
    from ctypes import wintypes
    fn = ctypes.WinDLL("kernel32", use_last_error=True).GetSystemFirmwareTable
    fn.argtypes = [wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p, wintypes.DWORD]
    fn.restype = wintypes.UINT
    provider = int.from_bytes(b"ACPI", "big")
    table = int.from_bytes(b"WPBT", "little")
    size = fn(provider, table, None, 0)
    if not size:
        raise ctypes.WinError(ctypes.get_last_error())
    if not HEADER_SIZE <= size <= MAX_SIZE:
        raise ValueError("Windows 回傳的大小超出限制")
    buffer = ctypes.create_string_buffer(size)
    count = fn(provider, table, buffer, size)
    if count != size:
        raise OSError("查詢失敗或表格大小改變")
    return buffer.raw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--file", type=Path, help="讀取既有表格檔案，省略時查詢 Windows")
    args = parser.parse_args()
    try:
        if args.file:
            with args.file.open("rb") as stream:
                data = stream.read(MAX_SIZE + 1)
        else:
            data = query_windows()
        print(json.dumps(inspect_header(data), indent=2))
    except (ValueError, OSError) as exc:
        print(json.dumps({"status": "UNAVAILABLE_OR_INVALID", "detail": str(exc)}))
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
