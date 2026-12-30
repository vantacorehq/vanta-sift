#!/usr/bin/env python3
"""Reproducible local throughput comparison for VantaSift and GNU grep."""
from __future__ import annotations

import argparse
import platform
import statistics
import subprocess
import time
from pathlib import Path


def command_output(command: list[str]) -> str:
    try:
        result = subprocess.run(command, check=False, capture_output=True, text=True)
    except OSError:
        return "unavailable"
    return (result.stdout or result.stderr).splitlines()[0] if (result.stdout or result.stderr) else "unknown"


def cpu_model() -> str:
    try:
        for line in Path("/proc/cpuinfo").read_text(encoding="utf-8").splitlines():
            if line.lower().startswith("model name"):
                return line.split(":", 1)[1].strip()
    except OSError:
        pass
    return platform.processor() or "unknown"


def measure(label: str, command: list[str], byte_count: int, warmups: int, repeats: int) -> None:
    for _ in range(warmups):
        result = subprocess.run(command, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=False)
        if result.returncode != 0:
            raise SystemExit(f"{label} warm-up failed ({result.returncode}): {result.stderr.decode(errors='replace')}")

    samples: list[float] = []
    for _ in range(repeats):
        started = time.perf_counter()
        result = subprocess.run(command, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, check=False)
        elapsed = time.perf_counter() - started
        if result.returncode != 0:
            raise SystemExit(f"{label} failed ({result.returncode}): {result.stderr.decode(errors='replace')}")
        samples.append(elapsed)

    ordered = sorted(samples)
    median = statistics.median(ordered)
    minimum = ordered[0]
    p99 = ordered[-1]
    throughput = byte_count / median / (1024 * 1024)
    p99_throughput = byte_count / p99 / (1024 * 1024)
    print(
        f"{label:28} p50={median:.4f}s  p99={p99:.4f}s  min={minimum:.4f}s  "
        f"throughput_p50={throughput:.1f} MiB/s  throughput_p99={p99_throughput:.1f} MiB/s"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", type=Path, default=Path("build/vanta-sift"))
    parser.add_argument("--output-dir", type=Path, default=Path("build/benchmark"))
    parser.add_argument("--size-mib", type=int, default=64)
    parser.add_argument("--warmups", type=int, default=1)
    parser.add_argument("--repeats", type=int, default=21)
    args = parser.parse_args()

    if args.size_mib < 1 or args.warmups < 0 or args.repeats < 1:
        parser.error("size-mib and repeats must be positive; warmups cannot be negative")
    binary = args.binary.resolve()
    if not binary.is_file():
        parser.error(f"binary does not exist: {binary}")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    size = args.size_mib * 1024 * 1024
    multi_path = args.output_dir / "multi-byte.bin"
    single_path = args.output_dir / "single-byte.bin"

    # The target is at EOF, forcing a full-file scan for both implementations.
    block = b"\0" * (1024 * 1024)
    with multi_path.open("wb") as stream:
        for _ in range(args.size_mib):
            stream.write(block)
        stream.seek(size - len(b"VANTASIFT_NEEDLE"))
        stream.write(b"VANTASIFT_NEEDLE")
    with single_path.open("wb") as stream:
        for _ in range(args.size_mib):
            stream.write(block)
        stream.seek(size - 1)
        stream.write(b"Z")

    print(f"Platform: {platform.platform()}")
    print(f"CPU: {cpu_model()}")
    print(f"Compiler: {command_output(['gcc', '--version'])}")
    print(f"Reference: {command_output(['grep', '--version'])}")
    print(f"Corpus: {args.size_mib} MiB; target at EOF; warmups={args.warmups}; repeats={args.repeats}")
    print("Throughput uses the full corpus size; median and minimum are wall-clock samples.")

    measure("VantaSift multi-byte", [str(binary), "VANTASIFT_NEEDLE", str(multi_path)], size, args.warmups, args.repeats)
    measure("GNU grep multi-byte", ["grep", "-aF", "VANTASIFT_NEEDLE", str(multi_path)], size, args.warmups, args.repeats)
    measure("VantaSift SSE2 single-byte", [str(binary), "Z", str(single_path)], size, args.warmups, args.repeats)
    measure("GNU grep single-byte", ["grep", "-aF", "Z", str(single_path)], size, args.warmups, args.repeats)


if __name__ == "__main__":
    main()
