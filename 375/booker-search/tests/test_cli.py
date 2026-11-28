"""End-to-end checks of saved coverage, parallel tasks, and interrupted resume."""
from __future__ import annotations

import hashlib
import json
from math import gcd
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time
import unittest

try:
    import fcntl
except ImportError:
    fcntl = None

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from booker_native import build_worker


class SavedSearch(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build_worker()

    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="booker-cli-", dir=ROOT / "build")
        self.addCleanup(self.temporary.cleanup)
        self.output = Path(self.temporary.name) / "run"

    def command(self, *arguments):
        return [sys.executable, str(ROOT / "search375.py"), *map(str, arguments)]

    def run_cli(self, *arguments, expected_code=0):
        result = subprocess.run(self.command(*arguments), capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode, expected_code, result.stderr + result.stdout)
        return result

    def search_arguments(self):
        return ["search", "--d-start", "1", "--d-stop", "101", "--ratio-max", "16",
                "--task-size", "17", "--workers", "2", "--include-imprimitive",
                "--output", self.output]

    def test_parallel_nonempty_run_and_completed_resume(self):
        arguments = self.search_arguments()
        summary = json.loads(self.run_cli(*arguments).stdout)
        self.assertEqual(summary["state"], "complete")
        self.assertEqual(summary["gaps_completed"], "100")
        self.assertEqual(summary["tasks_total"], 6)
        self.assertEqual(summary["primitive_solutions"], 0)
        self.assertEqual(summary["distinct_unordered_solutions"], 1)
        intervals = [(int(row["d_start"]), int(row["d_stop"]))
                     for row in summary["covered_intervals"]]
        self.assertEqual(intervals, [(1, 18), (18, 35), (35, 52),
                                     (52, 69), (69, 86), (86, 101)])
        hits = [json.loads(line) for line in (self.output / "hits.jsonl").read_text().splitlines()]
        self.assertTrue(hits)
        for row in hits:
            x, y, z = (int(row[key]) for key in ("x", "y", "z"))
            self.assertEqual(x ** 3 + y ** 3 + z ** 3, 375)
            self.assertEqual(gcd(gcd(x, y), z), 5)
        manifest_before = (self.output / "run.json").read_bytes()
        attempt_files = sorted(self.output.glob("task-*/attempt-*.jsonl"))
        resumed = json.loads(self.run_cli(*arguments, "--resume").stdout)
        self.assertEqual(resumed, summary)
        self.assertEqual((self.output / "run.json").read_bytes(), manifest_before)
        self.assertEqual(sorted(self.output.glob("task-*/attempt-*.jsonl")), attempt_files)
        verified = json.loads(self.run_cli("verify", self.output).stdout)
        self.assertEqual(verified, summary)

    def test_changed_options_or_saved_log_cannot_claim_verified_coverage(self):
        arguments = self.search_arguments()
        self.run_cli(*arguments)
        changed = list(arguments)
        changed[changed.index("--ratio-max") + 1] = "32"
        mismatch = self.run_cli(*changed, "--resume", expected_code=1)
        self.assertIn("resume requires", mismatch.stderr)
        manifest = json.loads((self.output / "run.json").read_text())
        saved = self.output / manifest["tasks"][0]["attempts"][0]["file"]
        original_hash = hashlib.sha256(saved.read_bytes()).hexdigest()
        with saved.open("a", encoding="utf-8") as stream:
            stream.write("\n")
        self.assertNotEqual(hashlib.sha256(saved.read_bytes()).hexdigest(), original_hash)
        rejected = self.run_cli("verify", self.output, expected_code=1)
        self.assertIn("hash changed", rejected.stderr)
        rejected = self.run_cli(*arguments, "--resume", expected_code=1)
        self.assertIn("hash changed", rejected.stderr)

    @unittest.skipIf(fcntl is None, "requires POSIX file locking")
    def test_concurrent_launcher_cannot_overwrite_or_start_a_locked_run(self):
        self.output.mkdir()
        lock_path = self.output / ".search.lock"
        marker = "held by the independent test process\n"
        with lock_path.open("w+", encoding="utf-8") as lock:
            lock.write(marker)
            lock.flush()
            fcntl.flock(lock.fileno(), fcntl.LOCK_EX | fcntl.LOCK_NB)
            rejected = self.run_cli(*self.search_arguments(), expected_code=1)
            self.assertIn("another search already holds", rejected.stderr)
            self.assertEqual(lock_path.read_text(encoding="utf-8"), marker)
            self.assertFalse((self.output / "run.json").exists())
            self.assertFalse(list(self.output.glob("task-*")))

    @unittest.skipUnless(hasattr(os, "killpg"), "requires POSIX process-group signals")
    def test_hard_kill_does_not_commit_partial_log_and_resume_restarts_the_gap(self):
        arguments = ["search", "--d-start", "1", "--d-stop", "100000001",
                     "--ratio-max", "1024", "--task-size", "100000000",
                     "--output", self.output]
        process = subprocess.Popen(self.command(*arguments), stdout=subprocess.PIPE,
                                   stderr=subprocess.PIPE, text=True, start_new_session=True)
        observed_chunk = False
        try:
            until = time.monotonic() + 10
            while process.poll() is None and time.monotonic() < until:
                logs = list(self.output.glob("task-*/attempt-*.jsonl"))
                if logs and '"type": "chunk"' in logs[0].read_text(encoding="utf-8"):
                    observed_chunk = True
                    break
                time.sleep(0.01)
            self.assertTrue(observed_chunk, "native worker must flush a real completed chunk")
            os.killpg(process.pid, signal.SIGKILL)
            process.communicate(timeout=10)
            self.assertEqual(process.returncode, -signal.SIGKILL)
        finally:
            if process.poll() is None:
                os.killpg(process.pid, signal.SIGKILL)
                process.communicate(timeout=10)
            if process.stdout:
                process.stdout.close()
            if process.stderr:
                process.stderr.close()
        checkpoint = json.loads((self.output / "run.json").read_text())
        self.assertEqual(checkpoint["tasks"][0]["d_next"], "1")
        self.assertEqual(checkpoint["tasks"][0]["attempts"], [])
        partial = json.loads(self.run_cli("verify", self.output, expected_code=2).stdout)
        self.assertEqual(partial["state"], "partial")
        self.assertEqual(partial["gaps_completed"], "0")
        resumed = json.loads(self.run_cli(*arguments, "--resume", "--deadline-seconds", "1",
                                         expected_code=2).stdout)
        self.assertEqual(resumed["state"], "partial")
        self.assertGreater(int(resumed["gaps_completed"]), 0)
        checkpoint = json.loads((self.output / "run.json").read_text())
        attempt, = checkpoint["tasks"][0]["attempts"]
        self.assertEqual(attempt["d_start"], "1")
        self.assertEqual(Path(attempt["file"]).name, "attempt-000002.jsonl")
        self.assertEqual(json.loads(self.run_cli("verify", self.output, expected_code=2).stdout), resumed)


if __name__ == "__main__":
    unittest.main()
