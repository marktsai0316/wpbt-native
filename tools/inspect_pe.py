"""唯讀檢查 PE 映像，不載入或執行檔案。"""
import argparse
import json
import struct
import sys
from pathlib import Path


def inspect(data):
    def block(offset, size):
        if offset < 0 or size < 0 or offset + size > len(data):
            raise ValueError("資料超出檔案邊界")
        return data[offset:offset + size]

    def number(offset, size=4):
        return int.from_bytes(block(offset, size), "little")

    if block(0, 2) != b"MZ":
        raise ValueError("非 MZ 格式")
    pe = number(60)
    if pe < 64 or block(pe, 4) != b"PE\0\0":
        raise ValueError("PE 標頭無效")
    machine, count = struct.unpack("<HH", block(pe + 4, 4))
    opt, size = pe + 24, number(pe + 20, 2)
    block(opt, size)
    magic = number(opt, 2)
    directories = {0x10b: 96, 0x20b: 112}.get(magic)
    if not directories or size < directories or not 1 <= count <= 96:
        raise ValueError("選用標頭或區段數無效")
    directory_count = number(opt + directories - 4)
    if directory_count > (size - directories) // 8:
        raise ValueError("資料目錄超出標頭")
    entry = number(opt + 16)
    subsystem = number(opt + 68, 2)
    image_size = number(opt + 56)
    sections = []
    for i in range(count):
        pos = opt + size + 40 * i
        name = block(pos, 8).split(b"\0")[0].decode("ascii", "replace")
        virtual, start, raw_size, raw = struct.unpack("<IIII", block(pos + 8, 16))
        flags = number(pos + 36)
        if raw_size and raw + raw_size > len(data):
            raise ValueError("區段超出檔案")
        sections.append((start, min(virtual or raw_size, raw_size), raw, flags, name))

    def locate(rva, length):
        hits = [(raw + rva - start, start + span - rva, flags, name)
                for start, span, raw, flags, name in sections
                if start <= rva and rva + length <= start + span]
        if len(hits) != 1 or not rva or rva + length > image_size:
            raise ValueError("RVA 無法唯一對應到檔案區段")
        return hits[0]

    def directory(index):
        if index >= directory_count:
            return 0, 0
        return struct.unpack("<II", block(opt + directories + index * 8, 8))

    offset, _, flags, section = locate(entry, 1)
    imports = []
    rva, length = directory(1)
    if rva or length:
        if not rva or length < 20:
            raise ValueError("匯入目錄無效")
        for i in range(min(length // 20, 1024)):
            pos = locate(rva + i * 20, 20)[0]
            descriptor = block(pos, 20)
            if not any(descriptor):
                break
            name_rva = number(pos + 12)
            pos, remaining, _, _ = locate(name_rva, 1)
            name, end, _ = block(pos, min(remaining, 256)).partition(b"\0")
            if not end or not name or any(c < 32 or c > 126 for c in name):
                raise ValueError("DLL 名稱無效")
            imports.append(name.decode("ascii"))
        else:
            raise ValueError("未找到匯入目錄終止項或項目過多")
    return dict(machine=hex(machine), format="PE32+" if magic == 0x20b else "PE32",
                subsystem={1: "Native", 2: "GUI", 3: "Console"}.get(subsystem, str(subsystem)),
                entry_rva=hex(entry), file_offset=hex(offset), section=section,
                executable_section=bool(flags & 0x20000000), imports=imports,
                delay_import_directory_present=any(directory(13)))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path)
    args = parser.parse_args()
    try:
        with args.file.open("rb") as stream:
            data = stream.read(64 * 1024 * 1024 + 1)
        if len(data) > 64 * 1024 * 1024:
            raise ValueError("檢查工具只接受 64 MiB 以內的映像")
        print(json.dumps(inspect(data), indent=2))
    except (OSError, ValueError) as error:
        print(error, file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
