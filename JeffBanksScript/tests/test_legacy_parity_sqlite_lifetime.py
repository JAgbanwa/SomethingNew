#!/usr/bin/env python3
"""The comparison test must close SQLite connections before removing temp DBs.

On Windows, merely leaving a `with sqlite3.connect(...)` block commits its
transaction but does NOT close the connection; Windows then refuses to delete
the tempfile. Keep references to each connection so this also fails on Linux.
"""
import importlib.util
from pathlib import Path
import sqlite3
import sys
from unittest.mock import patch

# Do not leave bytecode cache files in the authoritative source tree when
# loading another test file as a module.
sys.dont_write_bytecode = True

spec = importlib.util.spec_from_file_location(
    "legacy_parity_test_under_test", Path(__file__).with_name("verify_native_legacy_parity.py"))
reference = importlib.util.module_from_spec(spec)
spec.loader.exec_module(reference)


class TrackedConnection(sqlite3.Connection):
    explicitly_closed = False

    def close(self):
        self.explicitly_closed = True
        super().close()


def main():
    if len(sys.argv) != 4:
        raise ValueError("expected unchanged Python script, native executable, historical DB")
    python_source, executable, historical_database = map(Path, sys.argv[1:])
    real_connect = sqlite3.connect
    connections = []

    def tracked_connect(*args, **kwargs):
        kwargs["factory"] = TrackedConnection
        connection = real_connect(*args, **kwargs)
        connections.append(connection)  # Deliberately prevent CPython auto-cleanup.
        return connection

    try:
        with patch.object(sqlite3, "connect", new=tracked_connect):
            assert reference.test(python_source, executable, [(5, -4, -3), (-5, 4, 4)], 10) == 2
            assert reference.test_historical_database(
                python_source, executable, historical_database, 4) == 4
        assert len(connections) == 2, f"expected two DB connections, found {len(connections)}"
        assert all(conn.explicitly_closed for conn in connections), (
            "legacy comparison retained open SQLite handles; temporary DB deletion fails on Windows")
    finally:
        for conn in connections:
            if not conn.explicitly_closed:
                conn.close()  # Prevent leaked test resources after an assertion.
    print("PASS: both legacy differential test paths close SQLite connections explicitly")


if __name__ == "__main__":
    main()
