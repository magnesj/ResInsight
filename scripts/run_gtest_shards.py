#!/usr/bin/env python3
"""Run a GoogleTest executable as several parallel processes, one per shard.

Usage: run_gtest_shards.py [-j SHARDS] <test executable> [gtest arguments...]

The exit code is non-zero if any shard fails, and the output of failing shards is
printed. With --gtest_output, each shard writes its own report file, with the
shard index appended to the file name.
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile
import time


def shard_arguments(arguments: list[str], shard: int) -> list[str]:
    """Give each shard its own report file, to avoid overwriting each other"""
    result = []
    for argument in arguments:
        match = re.fullmatch(r"(--gtest_output=(xml|json))(?::(.*))?", argument)
        if match:
            option, extension, path = match.groups()
            if not path:
                path = f"test_detail.{extension}"
            elif path.endswith(("/", "\\")):
                path += f"test_detail.{extension}"
            root, suffix = os.path.splitext(path)
            argument = f"{option}:{root}_{shard}{suffix}"
        result.append(argument)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Run a GoogleTest executable in parallel shards."
    )
    parser.add_argument(
        "-j",
        "--shards",
        type=int,
        default=min(8, os.cpu_count() or 1),
        help="number of parallel processes (default: %(default)s)",
    )
    parser.add_argument("executable", help="path to the test executable")
    parser.add_argument(
        "gtest_args", nargs=argparse.REMAINDER, help="passed on to every shard"
    )
    args = parser.parse_args()
    if args.shards < 1:
        parser.error("the number of shards must be at least 1")

    start_time = time.monotonic()
    processes = []
    for shard in range(args.shards):
        env = dict(
            os.environ,
            GTEST_TOTAL_SHARDS=str(args.shards),
            GTEST_SHARD_INDEX=str(shard),
        )
        output = tempfile.TemporaryFile()
        process = subprocess.Popen(
            [args.executable, *shard_arguments(args.gtest_args, shard)],
            env=env,
            stdout=output,
            stderr=subprocess.STDOUT,
        )
        processes.append((process, output))

    failed_shards = []
    for shard, (process, output) in enumerate(processes):
        exit_code = process.wait()
        output.seek(0)
        text = output.read().decode("utf-8", errors="replace")
        output.close()

        passed = re.findall(r"^\[  PASSED  \] (\d+) test", text, re.MULTILINE)
        summary = f"{passed[-1]} passed" if passed else "no summary"
        print(
            f"Shard {shard + 1}/{args.shards}: exit code {exit_code}, {summary}",
            flush=True,
        )
        if exit_code != 0:
            failed_shards.append((shard, text))

    for shard, text in failed_shards:
        print(f"\n===== Output of failed shard {shard + 1}/{args.shards} =====")
        sys.stdout.flush()
        sys.stdout.buffer.write(text.encode("utf-8"))

    result = f"{len(failed_shards)} shard(s) FAILED" if failed_shards else "all passed"
    print(f"\n{args.shards} shards, {time.monotonic() - start_time:.1f} s: {result}")
    return 1 if failed_shards else 0


if __name__ == "__main__":
    sys.exit(main())
