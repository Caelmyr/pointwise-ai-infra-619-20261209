#!/usr/bin/env python3
"""Measure same-CLI output, wall time and actual process RSS on one host."""

import argparse
import json
from pathlib import Path
import re
from statistics import median
import subprocess
from time import perf_counter_ns

WARMUPS = 3
SAMPLES = 9
ROUNDS = 3
RSS_LIMIT = 16 * 1024
SPEEDUP = 10.0
STATS = re.compile(rb"plan (\d+) units (\d+) actions (\d+) inspected (\d+) arena_bytes (\d+)")
RSS = re.compile(rb"rss_kib ([0-9]+)")


def sample(executable, fixture):
    command = ["/usr/bin/time", "-f", "rss_kib %M", executable, fixture, "--stats"]
    start = perf_counter_ns()
    run = subprocess.run(command, capture_output=True, check=True, timeout=30)
    milliseconds = (perf_counter_ns() - start) / 1_000_000
    rows = run.stderr.splitlines()
    peak = RSS.fullmatch(rows[-1])
    assert peak, run.stderr
    stats = []
    for row in rows[:-1]:
        match = STATS.fullmatch(row)
        assert match, row
        stats.append([int(x) for x in match.groups()])
    return {"ms": milliseconds, "rss_kib": int(peak[1]), "stats": stats}, run.stdout


def compare(binaries, fixture, expected):
    order = list(binaries)
    rounds = []
    for trial in range(ROUNDS):
        runs = {name: [] for name in order}
        warmups = {name: [] for name in order}
        for index in range(SAMPLES + WARMUPS):
            offset = (index + trial) % len(order)
            for name in order[offset:] + order[:offset]:
                reading, report = sample(binaries[name], fixture)
                assert report == expected, name
                destination = warmups if index < WARMUPS else runs
                destination[name].append(reading)
        original = median(r["ms"] for r in runs["baseline"])
        metrics = {}
        for name in order:
            elapsed = median(r["ms"] for r in runs[name])
            peak = max(r["rss_kib"] for r in runs[name] + warmups[name])
            speedup = original / elapsed
            metrics[name] = dict(median_ms=elapsed, max_rss_kib=peak, speedup=speedup,
                                 passes=speedup >= SPEEDUP and peak <= RSS_LIMIT)
        rounds.append(dict(round=trial + 1, metrics=metrics, samples=runs, warmups=warmups))
        readings = ", ".join(f"{name} {m['median_ms']:.2f} ms, {m['max_rss_kib']} KiB, {m['speedup']:.2f}x"
                             for name, m in metrics.items())
        print(f"round {trial + 1}: {readings}", flush=True)
    return rounds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("candidate", type=Path)
    parser.add_argument("input", type=Path)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    binaries = {name: getattr(args, name).resolve(strict=True) for name in ("baseline", "candidate")}
    _, expected = sample(binaries["baseline"], args.input)
    rounds = compare(binaries, args.input, expected)
    if args.output:
        args.output.write_text(json.dumps(rounds, indent=2) + "\n")
    if not all(trial["metrics"]["candidate"]["passes"] for trial in rounds):
        raise SystemExit("candidate failed an elapsed-time or RSS budget")


if __name__ == "__main__":
    main()
