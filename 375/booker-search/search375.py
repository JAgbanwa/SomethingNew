#!/usr/bin/env python3
"""Run, resume, and verify a finite primitive sum-of-three-cubes search at 375."""
from __future__ import annotations

import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
import fcntl
import hashlib
import json
from math import gcd, isqrt
import os
from pathlib import Path
import signal
import sys
import threading
import time

import booker_native as native
from reference_booker import SearchStats, search as reference_search

RUN_SCHEMA = "booker375-run-v1"
MAX_TASKS = 100_000
ROOT = Path(__file__).resolve().parent
SOURCE_FILES = ("search375.py", "booker_native.py", "bs_worker.cpp", "reference_booker.py")


def exact_integer(value: str) -> int:
    """Decimal integers only: accepting a rounded float would change coverage."""
    try:
        return native._integer(value, "argument")
    except ValueError as exc:
        raise argparse.ArgumentTypeError(str(exc)) from exc


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def atomic_json(path: Path, value: dict) -> None:
    temporary = path.with_name(path.name + ".tmp")
    with temporary.open("w", encoding="utf-8") as stream:
        json.dump(value, stream, indent=2, sort_keys=True)
        stream.write("\n")
        stream.flush()
        os.fsync(stream.fileno())
    os.replace(temporary, path)


def options_from_args(args: argparse.Namespace) -> dict:
    region = native.validate_gap(args.d_start, args.d_stop, args.ratio_max)
    if not 0 <= args.z_max < 2 ** 126:
        raise ValueError("z-max must be in [0, 2^126); zero means no extra cap")
    if args.workers < 1 or args.task_size < 1 or args.deadline_seconds < 0:
        raise ValueError("workers/task-size must be positive; deadline-seconds cannot be negative")
    return {**{key: str(value) for key, value in region.items()},
            "z_max": str(args.z_max), "task_size": str(args.task_size), "k": "375",
            "primitive": not args.include_imprimitive,
            "reciprocity": not args.no_reciprocity,
            "adaptive_sieve": not args.no_adaptive_sieve,
            "square_sieve": not args.no_square_sieve}


def make_tasks(options: dict) -> list[dict]:
    start, stop, size = (int(options[key]) for key in ("d_start", "d_stop", "task_size"))
    if size < 1 or (stop - start + size - 1) // size > MAX_TASKS:
        raise ValueError(f"one run supports at most {MAX_TASKS} tasks; increase --task-size or split the gap interval")
    return [{"id": index, "d_start": str(begin), "d_stop": str(min(begin + size, stop)),
             "d_next": str(begin), "attempts": []}
            for index, begin in enumerate(range(start, stop, size))]


def verify_stream(path: Path, options: dict, start: int, stop: int) -> dict:
    """Independently replay a saved native protocol, including exact hit checks."""
    rows = path.read_text(encoding="utf-8").splitlines()
    if len(rows) < 2:
        raise ValueError(f"incomplete stream: {path}")
    first = json.loads(rows[0])
    expected = {"type": "start", "engine": "booker-sutherland",
                "version": native.WORKER_VERSION, "method": native.METHOD,
                "z_lo": "floor(3847*d/1000)", "pair_sum_sign": "opposite_z",
                **{key: options[key] for key in
                   ("primitive", "reciprocity", "adaptive_sieve", "square_sieve")}}
    if any(first.get(key) != value for key, value in expected.items()):
        raise ValueError(f"start metadata mismatch: {path}")
    scope = {"k": 375, "d_start": start, "d_stop": stop,
             "ratio_max": int(options["ratio_max"]), "z_max": int(options["z_max"]),
             "sieve_limit": isqrt(stop - 1)}
    if any(native._integer(first.get(key), key) != value for key, value in scope.items()):
        raise ValueError(f"stream region mismatch: {path}")
    native._seconds(first, "setup_seconds")
    next_d, pending_hits, pending_primitive, last_hit_d = start, 0, 0, start - 1
    totals = dict.fromkeys(native.COUNTERS, 0)
    hits, seen = [], set()
    terminal = None
    for line in rows[1:]:
        record = json.loads(line)
        if not isinstance(record, dict) or terminal is not None:
            raise ValueError(f"invalid or trailing protocol record: {path}")
        kind = record.get("type")
        if kind == "hit":
            xyz = native._verify_hit(record, target=375, start=start, stop=stop,
                ratio=int(options["ratio_max"]), primitive=options["primitive"],
                z_max=int(options["z_max"]))
            gap = abs(xyz[0] + xyz[1])
            if xyz in seen or gap < next_d or gap < last_hit_d:
                raise ValueError(f"duplicate/regressing hit: {path}")
            seen.add(xyz)
            hits.append(record)
            last_hit_d = gap
            pending_hits += 1
            pending_primitive += int(record["primitive"])
        elif kind == "chunk":
            begin = native._integer(record.get("d_start"), "chunk start")
            end = native._integer(record.get("d_stop"), "chunk stop")
            if not next_d == begin < end <= stop or pending_hits and last_hit_d >= end:
                raise ValueError(f"noncontiguous chunk or uncovered hit: {path}")
            native._seconds(record, "seconds")
            counters = native._validate_counters(record, begin, end,
                primitive=options["primitive"], emitted_hits=pending_hits,
                emitted_primitive=pending_primitive)
            for key, value in counters.items():
                totals[key] += value
            next_d, pending_hits, pending_primitive = end, 0, 0
        elif kind == "end":
            if native._integer(record.get("d_next"), "terminal prefix") != next_d or pending_hits:
                raise ValueError(f"terminal prefix mismatch: {path}")
            if next_d == stop:
                if record.get("state") != "complete" or record.get("reason") != "complete":
                    raise ValueError(f"contradictory completion: {path}")
            elif record.get("state") != "partial" or record.get("reason") not in ("deadline", "signal"):
                raise ValueError(f"invalid partial completion: {path}")
            if record.get("reason") == "deadline" and not int(first["deadline_seconds"]):
                raise ValueError(f"unrequested deadline: {path}")
            terminal = record
        else:
            raise ValueError(f"unknown protocol record {kind!r}: {path}")
    if terminal is None:
        raise ValueError(f"missing terminal record: {path}")
    return {"d_start": str(start), "d_stop": str(stop), "d_next": str(next_d),
            "state": terminal["state"], "reason": terminal["reason"],
            "counters": {key: str(value) for key, value in totals.items()}, "hits": hits}


def safe_child(root: Path, name: str) -> Path:
    path = (root / name).resolve()
    if not path.is_relative_to(root.resolve()):
        raise ValueError("run manifest contains a path outside its result directory")
    return path


def validate_run(output: Path, manifest: dict) -> tuple[dict, list[dict]]:
    """Recheck task partition, immutable logs, exact hits, and every covered prefix."""
    if manifest.get("schema") != RUN_SCHEMA or manifest.get("k") != "375":
        raise ValueError("unsupported run manifest")
    options = manifest["options"]
    native.validate_gap(int(options["d_start"]), int(options["d_stop"]), int(options["ratio_max"]))
    if int(options["task_size"]) < 1:
        raise ValueError("invalid task size")
    expected_tasks = make_tasks(options)
    if len(expected_tasks) != len(manifest["tasks"]):
        raise ValueError("task partition length mismatch")
    totals = dict.fromkeys(native.COUNTERS, 0)
    all_hits, covered, complete_tasks = [], 0, 0
    for expected, task in zip(expected_tasks, manifest["tasks"]):
        if any(task.get(key) != expected[key] for key in ("id", "d_start", "d_stop")):
            raise ValueError("task partition has an overlap, omission, or wrong endpoint")
        next_d, stop = int(task["d_start"]), int(task["d_stop"])
        for attempt in task["attempts"]:
            path = safe_child(output, attempt["file"])
            if sha256(path) != attempt["sha256"]:
                raise ValueError(f"saved stream hash changed: {path}")
            report = verify_stream(path, options, next_d, stop)
            if any(report[key] != attempt[key] for key in ("d_start", "d_stop", "d_next", "state", "reason", "counters")):
                raise ValueError(f"saved stream and checkpoint disagree: {path}")
            next_d = int(report["d_next"])
            all_hits.extend(report["hits"])
            for key in totals:
                totals[key] += int(report["counters"][key])
        if str(next_d) != task["d_next"]:
            raise ValueError("task prefix disagrees with its validated attempts")
        covered += next_d - int(task["d_start"])
        complete_tasks += next_d == stop
    if totals["d_total"] != covered:
        raise ValueError("run counters disagree with covered gaps")
    canonical = {tuple(sorted(int(hit[name]) for name in ("x", "y", "z"))) for hit in all_hits}
    primitive = sum(gcd(gcd(*xyz[:2]), xyz[2]) == 1 for xyz in canonical)
    summary = {"schema": "booker375-summary-v1", "k": "375", "options": options,
               "state": "complete" if complete_tasks == len(expected_tasks) else "partial",
               "tasks_complete": complete_tasks, "tasks_total": len(expected_tasks),
               "gaps_completed": str(covered),
               "counters": {key: str(value) for key, value in totals.items()},
               "distinct_unordered_solutions": len(canonical), "primitive_solutions": primitive,
               "covered_intervals": [{"d_start": task["d_start"], "d_stop": task["d_next"]}
                                     for task in manifest["tasks"] if task["d_next"] != task["d_start"]],
               "coverage": "Declared gap/ratio/sign region intersected with the optional |z| cap; not a whole coordinate box.",
               "source_sha256": manifest["source_sha256"], "binary_sha256": manifest["binary_sha256"]}
    return summary, all_hits


def run_attempt(task: dict, options: dict, output: Path, worker: Path,
                deadline: int, cancelled: threading.Event) -> dict | None:
    if cancelled.is_set():
        return None
    directory = output / f"task-{task['id']:06d}"
    directory.mkdir(exist_ok=True)
    attempt_number = 1
    while (directory / f"attempt-{attempt_number:06d}.jsonl").exists():
        attempt_number += 1
    path = directory / f"attempt-{attempt_number:06d}.jsonl"
    start, stop = int(task["d_next"]), int(task["d_stop"])
    started = time.monotonic()
    with path.open("x", encoding="utf-8") as stream:
        for record in native.iter_gap(start, stop, int(options["ratio_max"]), worker=worker,
                primitive=options["primitive"], deadline_seconds=deadline,
                reciprocity=options["reciprocity"], adaptive_sieve=options["adaptive_sieve"],
                square_sieve=options["square_sieve"], z_max=int(options["z_max"]),
                cancel_event=cancelled):
            stream.write(json.dumps(record, sort_keys=True) + "\n")
            stream.flush()
        os.fsync(stream.fileno())
    report = verify_stream(path, options, start, stop)
    report.pop("hits")
    return {**report, "file": str(path.relative_to(output)), "sha256": sha256(path),
            "elapsed_seconds": time.monotonic() - started}


def search_command(args: argparse.Namespace) -> int:
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    with (output / ".search.lock").open("a", encoding="utf-8") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError as exc:
            raise ValueError("another search already holds this output directory") from exc
        return _search_locked(args)


def _search_locked(args: argparse.Namespace) -> int:
    options = options_from_args(args)
    output = args.output.resolve()
    manifest_path = output / "run.json"
    fingerprints = {name: sha256(ROOT / name) for name in SOURCE_FILES}
    worker = native.build_worker()
    binary_hash = sha256(worker)
    if args.resume:
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        if manifest.get("options") != options or manifest.get("source_sha256") != fingerprints:
            raise ValueError("resume requires the original search options and source files")
        if manifest.get("binary_sha256") != binary_hash:
            raise ValueError("resume requires the original worker binary; use a new output directory")
        validate_run(output, manifest)
    else:
        if output.exists() and any(path.name != ".search.lock" for path in output.iterdir()):
            raise ValueError("output directory is not empty; use --resume or a new directory")
        output.mkdir(parents=True, exist_ok=True)
        manifest = {"schema": RUN_SCHEMA, "k": "375", "options": options,
                    "source_sha256": fingerprints, "binary_sha256": binary_hash,
                    "tasks": make_tasks(options)}
        atomic_json(manifest_path, manifest)
    cancelled = threading.Event()
    previous_handlers = {}
    for signum in (signal.SIGINT, signal.SIGTERM):
        previous_handlers[signum] = signal.signal(signum, lambda *_: cancelled.set())
    failures = []
    try:
        with ThreadPoolExecutor(max_workers=args.workers) as pool:
            futures = {pool.submit(run_attempt, task, options, output, worker,
                                    args.deadline_seconds, cancelled): task
                       for task in manifest["tasks"] if task["d_next"] != task["d_stop"]}
            for future in as_completed(futures):
                task = futures[future]
                try:
                    attempt = future.result()
                    if attempt is not None:
                        task["attempts"].append(attempt)
                        task["d_next"] = attempt["d_next"]
                        atomic_json(manifest_path, manifest)
                        print(f"task {task['id']}: {attempt['state']}, next d={task['d_next']}",
                              file=sys.stderr, flush=True)
                except Exception as exc:
                    cancelled.set()
                    failures.append(str(exc))
    finally:
        for signum, previous in previous_handlers.items():
            signal.signal(signum, previous)
    summary, hits = validate_run(output, manifest)
    atomic_json(output / "summary.json", summary)
    with (output / "hits.jsonl").open("w", encoding="utf-8") as stream:
        for hit in hits:
            stream.write(json.dumps(hit, sort_keys=True) + "\n")
    print(json.dumps(summary, indent=2, sort_keys=True))
    if failures:
        raise native.BSWorkerError("; ".join(failures))
    return 0 if summary["state"] == "complete" else 2


def verify_command(args: argparse.Namespace) -> int:
    manifest = json.loads((args.output / "run.json").read_text(encoding="utf-8"))
    summary, _ = validate_run(args.output, manifest)
    print(json.dumps(summary, indent=2, sort_keys=True))
    return 0 if summary["state"] == "complete" else 2


def reference_command(args: argparse.Namespace) -> int:
    if not 1 <= args.d_start < args.d_stop or args.z_max < 0:
        raise ValueError("need 1 <= d-start < d-stop and z-max >= 0")
    stats = SearchStats()
    hits = list(reference_search(375, args.d_start, args.d_stop - 1, -args.z_max, args.z_max,
                                primitive_only=not args.include_imprimitive, stats=stats))
    result = {"schema": "booker375-reference-v1", "k": "375", "state": "complete",
              "d_start": str(args.d_start), "d_stop": str(args.d_stop), "z_max": str(args.z_max),
              "primitive": not args.include_imprimitive,
              "coverage": "All integer triples with x>=y, d_start<=|x+y|<d_stop and |z|<=z_max; includes small/equal coordinates.",
              "hits": [{name: str(value) for name, value in zip(("x", "y", "z"), xyz)} for xyz in hits],
              "counters": {key: str(value) for key, value in stats.as_dict().items()}}
    print(json.dumps(result, indent=2, sort_keys=True))
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("build", help="compile the C++17/GMP worker")
    run = commands.add_parser("search", help="run or resume a native finite gap search")
    run.add_argument("--d-start", type=exact_integer, default=1)
    run.add_argument("--d-stop", type=exact_integer, required=True, help="exclusive upper gap bound")
    run.add_argument("--ratio-max", type=exact_integer, default=1024)
    run.add_argument("--z-max", type=exact_integer, default=0, help="optional inclusive |z| cap; 0 disables it")
    run.add_argument("--workers", type=exact_integer, default=1)
    run.add_argument("--task-size", type=exact_integer, default=1_000_000)
    run.add_argument("--deadline-seconds", type=exact_integer, default=0,
                     help="soft time budget per task attempt, including initialization")
    run.add_argument("--output", type=Path, required=True)
    run.add_argument("--resume", action="store_true")
    run.add_argument("--include-imprimitive", action="store_true", help="diagnostic positive controls only")
    run.add_argument("--no-reciprocity", action="store_true", help="diagnostic comparison")
    run.add_argument("--no-adaptive-sieve", action="store_true", help="diagnostic comparison")
    run.add_argument("--no-square-sieve", action="store_true", help="diagnostic comparison")
    verify = commands.add_parser("verify", help="recheck a saved run's logs, coverage and exact hits")
    verify.add_argument("output", type=Path)
    reference = commands.add_parser("reference", help="portable full-rectangle reference for small checks")
    reference.add_argument("--d-start", type=exact_integer, default=1)
    reference.add_argument("--d-stop", type=exact_integer, required=True)
    reference.add_argument("--z-max", type=exact_integer, required=True)
    reference.add_argument("--include-imprimitive", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.command == "build":
            print(native.build_worker())
            return 0
        if args.command == "search":
            return search_command(args)
        if args.command == "verify":
            return verify_command(args)
        return reference_command(args)
    except (ValueError, OSError, KeyError, TypeError, native.BSWorkerError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
