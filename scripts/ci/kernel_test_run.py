#!/usr/bin/env python3
# Headless Renode kernel test run. Loads the kernel test ELF, runs for a fixed
# time, and reads the KTES results block out of RAM (tests/kernel_test.c).

# Pass needs g_kt_done == 1 AND g_kt_fail == 0. A kernel bug can hang the
# suite while fail still reads 0, so fail alone is not a safe gate.
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

KT_MAGIC_EXPECTED = 0x4B544553  # "KTES"
SECTIONS = [
    "tick/clock",
    "semaphores",
    "ISR semaphore give",
    "mutex basics",
    "mutex contention handoff",
    "priority inheritance",
    "round robin + register preservation",
    "queue",
    "lock-free SPSC queue",
    "mempool",
    "task accounting + capacity",
    "periodic wait + deadline tracking",
]
NOT_RUN = 0xFFFFFFFF  # per section marker set before the runner starts

RESC_HEADER = """\
using sysbus

mach create "rtos"
machine LoadPlatformDescription @{platform}
sysbus LoadELF @{elf}
emulation RunFor "{run_for}"
"""


def nm_symbol_address(nm, elf, symbol):
    out = subprocess.run([nm, elf], capture_output=True, text=True, check=True).stdout
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] == symbol:
            return int(parts[0], 16)
    raise SystemExit(
        f"symbol '{symbol}' not found in {elf} -- was it built with APP_SRC=tests/kernel_test.c?"
    )


def run_renode(renode, resc_path):
    proc = subprocess.run(
        [renode, "--disable-gui", "--console", str(resc_path)],
        capture_output=True, text=True, timeout=300,
    )
    return proc.stdout + proc.stderr


def parse_hex_after_label(log, label):
    m = re.search(re.escape(label) + r"\s*\n\s*(0x[0-9A-Fa-f]+)", log)
    if not m:
        return None
    return int(m.group(1), 16)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--elf", required=True)
    ap.add_argument("--platform", required=True, help="Renode .repl platform description")
    ap.add_argument("--run-for", default="00:00:10", help="Renode 'emulation RunFor' duration")
    ap.add_argument("--renode", default="renode")
    ap.add_argument("--nm", default="arm-none-eabi-nm")
    args = ap.parse_args()

    elf = Path(args.elf).resolve()
    platform = Path(args.platform).resolve()
    if not elf.exists():
        raise SystemExit(f"ELF not found: {elf}")
    if not platform.exists():
        raise SystemExit(f"platform description not found: {platform}")

    addrs = {
        name: nm_symbol_address(args.nm, str(elf), name)
        for name in ("g_kt_magic", "g_kt_done", "g_kt_pass", "g_kt_fail", "g_kt_results")
    }

    resc_lines = [RESC_HEADER.format(platform=platform, elf=elf, run_for=args.run_for)]
    for name, addr in addrs.items():
        if name == "g_kt_results":
            continue
        resc_lines.append(f'echo "{name}:"\nsysbus ReadDoubleWord {hex(addr)}\n')
    for i in range(len(SECTIONS)):
        resc_lines.append(
            f'echo "sec{i}:"\nsysbus ReadDoubleWord {hex(addrs["g_kt_results"] + 4 * i)}\n'
        )
    resc_lines.append("quit\n")

    with tempfile.NamedTemporaryFile("w", suffix=".resc", delete=False) as f:
        f.write("".join(resc_lines))
        resc_path = Path(f.name)

    try:
        log = run_renode(args.renode, resc_path)
    finally:
        resc_path.unlink(missing_ok=True)

    magic = parse_hex_after_label(log, "g_kt_magic:")
    done = parse_hex_after_label(log, "g_kt_done:")
    passed = parse_hex_after_label(log, "g_kt_pass:")
    failed = parse_hex_after_label(log, "g_kt_fail:")
    sections = [parse_hex_after_label(log, f"sec{i}:") for i in range(len(SECTIONS))]

    def show(v):
        return f"{v:#x}" if v is not None else "<not found>"

    print(f"magic = {show(magic)}  done = {show(done)}  pass = {show(passed)}  fail = {show(failed)}")
    for i, (name, fails) in enumerate(zip(SECTIONS, sections)):
        if fails is None:
            state = "<not found>"
        elif fails == NOT_RUN:
            state = "NOT RUN"
        else:
            state = "ok" if fails == 0 else f"{fails} FAILED"
        print(f"  sec{i:<2} {name:<38} {state}")

    failures = []
    if magic != KT_MAGIC_EXPECTED:
        failures.append(
            f"g_kt_magic == {show(magic)}, expected {KT_MAGIC_EXPECTED:#x} -- "
            "results block missing (wrong ELF or RAM layout changed)"
        )
    if done != 1:
        failures.append(
            f"g_kt_done == {show(done)} -- suite never finished "
            "(hang or fault mid-run; fail counts below only cover sections that ran)"
        )
    if failed != 0:
        failures.append(f"g_kt_fail == {show(failed)} -- see per-section counts above")

    if failures:
        print("\nFAIL:")
        for msg in failures:
            print(f"  - {msg}")
        print("\n--- Renode log ---")
        print(log)
        sys.exit(1)

    print(f"\nPASS: kernel test suite completed, {passed} checks, 0 failures")


if __name__ == "__main__":
    main()
