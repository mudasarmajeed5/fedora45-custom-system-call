#!/usr/bin/env python3
"""Add family_usage to a writable x86-64 Linux source tree."""

import argparse
import re
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("kernel_tree", type=Path)
tree = parser.parse_args().kernel_tree
repo = Path(__file__).resolve().parents[1]

makefile = tree / "kernel/Makefile"
header = tree / "include/linux/syscalls.h"
table = tree / "arch/x86/entry/syscalls/syscall_64.tbl"
object_rule = "obj-y += family_usage.o"
prototype = (
    "struct family_usage_info;\n"
    "asmlinkage long sys_family_usage(pid_t pid, "
    "struct family_usage_info __user *info);\n"
)

try:
    make_text = makefile.read_text()
    header_text = header.read_text()
    table_text = table.read_text()
    entries = list(re.finditer(r"^([0-9]+)[ \t]+(\w+)[ \t]+(\w+)[^\n]*", table_text, re.M))
    existing = [entry for entry in entries if entry[3] == "family_usage"]
    if existing:
        entry = existing[0]
        number = int(entry[1])
        if (
            len(existing) != 1
            or sum(int(row[1]) == number for row in entries) != 1
            or not 0 < number < 512
            or entry[2] not in ("64", "common")
            or entry[0].split()[3:4] != ["sys_family_usage"]
        ):
            parser.exit(1, "Conflicting family_usage entry in syscall_64.tbl.\n")
    else:
        native_entries = [entry for entry in entries if int(entry[1]) < 512]
        if not native_entries:
            parser.exit(1, "No native entries found below the x32 range.\n")
        last = max(native_entries, key=lambda entry: int(entry[1]))
        number = int(last[1]) + 1
        if number >= 512:
            parser.exit(1, "No room after the last syscall below the x32 range.\n")
        end = last.end()
        table_text = (
            table_text[:end] + f"\n{number}\tcommon\tfamily_usage\tsys_family_usage"
            + table_text[end:]
        )

    if object_rule not in make_text.splitlines():
        make_text = make_text.rstrip("\n") + "\n" + object_rule + "\n"
    if prototype not in header_text:
        end = header_text.rfind("\n#endif")
        if end < 0 or "sys_family_usage(" in header_text:
            parser.exit(1, "Could not safely add the declaration to syscalls.h.\n")
        header_text = header_text[:end] + "\n\n" + prototype + header_text[end + 1:]

    for name in ("include/uapi/linux/family_usage.h", "kernel/family_usage.c"):
        destination = tree / name
        source = (repo / name).read_text()
        if destination.exists() and destination.read_text() != source:
            parser.exit(1, f"Refusing to replace existing {destination}.\n")
        if not destination.exists():
            destination.write_text(source)
    makefile.write_text(make_text)
    header.write_text(header_text)
    table.write_text(table_text)
except OSError as error:
    parser.exit(1, f"{error}\n")

print(number)
