"""Tests of tools/level_solver/solve.py (needs ./tools/level_solver/diorama_solve, built by `make solver`)."""
import json
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "tools" / "level_solver" / "solve.py"
LEVELS = "tests/levels/solver/"


def solve(*args):
    done = subprocess.run([sys.executable, "-I", str(SCRIPT), *args], cwd=ROOT, capture_output=True, text=True)
    return done


class SolveCli(unittest.TestCase):
    def test_json_solved(self):
        done = solve(LEVELS + "push.txt", "--json")
        self.assertEqual(done.returncode, 0, done.stderr)
        result = json.loads(done.stdout)
        self.assertEqual(result["schema_version"], 1)
        self.assertEqual(result["status"], "SOLVED")
        self.assertEqual(result["optimal_cost"], 4)
        self.assertEqual([s["action"] for s in result["solution"]], ["PUSH", "PUSH", "WALK", "WALK"])
        self.assertEqual(result["measures"]["pushes_in_solution"], 2)
        self.assertEqual(result["measures"]["mechanics_used"], ["PUSH"])
        self.assertTrue(result["search"]["complete"])

    def test_readable_report(self):
        done = solve(LEVELS + "lotus_optional.txt", "--collectibles")
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertIn("Statut : SOLVED", done.stdout)
        self.assertIn("Tous les lotus puis victoire : 4 actions", done.stdout)
        self.assertIn("not a difficulty score", done.stdout)

    def test_unsolvable_is_not_incomplete(self):
        result = json.loads(solve(LEVELS + "blocked.txt", "--json").stdout)
        self.assertEqual(result["status"], "UNSOLVABLE")
        self.assertTrue(result["search"]["complete"])

    def test_cap_gives_incomplete(self):
        result = json.loads(solve("tests/levels/unsolvable.txt", "--json", "--max-states", "3").stdout)
        self.assertEqual(result["status"], "INCOMPLETE")
        self.assertEqual(result["search"]["limit"], "max_states")

    def test_invalid_level(self):
        result = json.loads(solve("tests/levels/too_wide.txt", "--json").stdout)
        self.assertEqual(result["status"], "INVALID_LEVEL")
        self.assertIn("bad row width", result["error"])
        self.assertIsNone(result["measures"])

    def test_missing_file(self):
        result = json.loads(solve("tests/levels/missing_file.txt", "--json").stdout)
        self.assertEqual(result["status"], "INVALID_LEVEL")

    def test_deadlock_example(self):
        result = json.loads(solve(LEVELS + "deadlock.txt", "--json").stdout)
        self.assertGreater(result["deadlocks"]["dead_states"], 0)
        self.assertGreater(len(result["deadlocks"]["example"]), 0)


if __name__ == "__main__":
    unittest.main()
