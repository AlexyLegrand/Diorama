#!/usr/bin/env python3
"""Diorama level solver CLI: a thin wrapper around the C solver (tools/level_solver/diorama_solve).

The rules live in the game's C code (src/world/solver.c reuses movement_plan and platform_rotate).
This script only runs the binary, prints a readable report or the JSON, and adds derived measures.
Run it with `python3 -I tools/level_solver/solve.py LEVEL.txt` (stdlib only).
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BINARY = ROOT / "tools" / "level_solver" / "diorama_solve"

MEASURES_NOTE = "measures of this level, not a difficulty score"


def ensure_binary():
    if not BINARY.exists():
        subprocess.run(["make", "solver"], cwd=ROOT, check=True, stdout=sys.stderr)


def run_solver(level, max_states, max_seconds, collectibles):
    ensure_binary()
    command = [str(BINARY), str(level)]
    if max_states:
        command += ["--max-states", str(max_states)]
    if max_seconds:
        command += ["--max-seconds", str(max_seconds)]
    if collectibles:
        command.append("--collectibles")
    done = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    if done.returncode != 0:
        raise SystemExit(f"solver failed ({done.returncode}): {done.stderr.strip()}")
    return json.loads(done.stdout)


def derived_measures(result):
    """Numbers computed from the solver output. Counts refer to the one optimal solution the search found."""
    solution = result["solution"]
    kinds = {}
    for step in solution:
        kinds[step["action"]] = kinds.get(step["action"], 0) + 1
    search = result["search"]
    deadlocks = result["deadlocks"]
    expanded = search["states_expanded"]
    measures = {
        "note": MEASURES_NOTE,
        "optimal_cost": result["optimal_cost"],
        "actions_by_kind": kinds,
        "mechanics_used": sorted(k for k in kinds if k != "WALK"),
        "pushes_in_solution": kinds.get("PUSH", 0),
        "cranks_in_solution": kinds.get("CRANK", 0),
        "states_visited": search["states_visited"],
        "average_branching_factor": round(search["transitions_valid"] / expanded, 3) if expanded else None,
        "dead_state_fraction": None,
        "lotus_reachable": sum(1 for lotus in result["lotus"] if lotus["reachable"]),
        "lotus_total": len(result["lotus"]),
        "lotus_on_optimal_solution": sum(1 for lotus in result["lotus"] if lotus["on_solution"]),
    }
    if deadlocks is not None and search["states_visited"]:
        measures["dead_state_fraction"] = round(deadlocks["dead_states"] / search["states_visited"], 4)
    return measures


def fmt_pos(pos):
    return "({}, {}, {})".format(*pos)


def fmt_step(index, step):
    text = f"  {index + 1:>3}. {step['action']:<11} {step['direction']:<5} {fmt_pos(step['from'])} -> {fmt_pos(step['to'])}"
    if "crate_from" in step:
        text += f"  caisse {fmt_pos(step['crate_from'])} -> {fmt_pos(step['crate_to'])}"
    if step["lotus_gained"]:
        text += f"  lotus {step['lotus_gained']}"
    return text


def report(result, measures):
    search = result["search"]
    lines = [f"Niveau : {result['level']}", f"Statut : {result['status']}"]
    if result["error"]:
        lines.append(f"Erreur : {result['error']}")
    for warning in result["warnings"]:
        lines.append(f"Avertissement : {warning}")
    if result["status"] == "INVALID_LEVEL":
        return "\n".join(lines)
    complete = "oui" if search["complete"] else f"NON (limite : {search['limit']})"
    lines.append(f"Recherche exhaustive : {complete}")
    lines.append(f"États visités : {search['states_visited']}, transitions examinées : {search['transitions_examined']}, "
                 f"durée : {search['time_ms']} ms")
    lines.append(f"Graine atteignable : {'oui' if result['goal_reachable'] else 'non'}")
    if result["solution"]:
        lines.append(f"Meilleure solution ({result['optimal_cost']} actions) :")
        lines += [fmt_step(i, step) for i, step in enumerate(result["solution"])]
    for lotus in result["lotus"]:
        state = f"atteint en {lotus['cost']} actions" if lotus["reachable"] else "inatteignable"
        extra = ", sur la solution optimale" if lotus["on_solution"] else ""
        if lotus["win_cost"] >= 0:
            extra += f", victoire avec lui en {lotus['win_cost']}"
        lines.append(f"Lotus {lotus['index']} {fmt_pos(lotus['pos'])} : {state}{extra}")
    collect = result["collect_all"]
    if collect is not None:
        if collect["status"] == "SOLVED":
            lines.append(f"Tous les lotus puis victoire : {collect['cost']} actions")
        else:
            lines.append(f"Tous les lotus puis victoire : {collect['status']} (limite : {collect['limit']})")
    deadlocks = result["deadlocks"]
    if deadlocks is not None:
        lines.append(f"Impasses : {deadlocks['dead_states']} états morts "
                     f"({deadlocks['dead_without_moves']} sans action), {deadlocks['dead_entries']} transitions qui y mènent, "
                     f"{deadlocks['one_way_states']} états sans retour au départ mais gagnants")
        if deadlocks["example"]:
            lines.append("  Exemple menant à un état mort :")
            lines += [fmt_step(i, step) for i, step in enumerate(deadlocks["example"])]
    for entrance in result["entrances"]:
        lines.append(f"Entrée {entrance['index']} {fmt_pos(entrance['pos'])} : "
                     f"{'atteignable' if entrance['reachable'] else 'inatteignable'}")
    lines.append(f"Mesures ({MEASURES_NOTE}) :")
    for key, value in measures.items():
        if key != "note":
            lines.append(f"  {key} : {value}")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description="Solve a Diorama level with the game's own rules.")
    parser.add_argument("level", help="level file, e.g. levels/world_1/level_1.txt")
    parser.add_argument("--json", action="store_true", help="print the solver JSON plus a 'measures' object")
    parser.add_argument("--max-states", type=int, default=0, help="distinct states kept per search (default 1000000)")
    parser.add_argument("--max-seconds", type=float, default=0.0, help="CPU time budget per search (default unlimited)")
    parser.add_argument("--collectibles", action="store_true", help="also search for a run that picks up every lotus")
    args = parser.parse_args()
    result = run_solver(args.level, args.max_states, args.max_seconds, args.collectibles)
    measures = derived_measures(result) if result["status"] != "INVALID_LEVEL" else None
    if args.json:
        result["measures"] = measures
        print(json.dumps(result, indent=2))
    else:
        print(report(result, measures))


if __name__ == "__main__":
    main()
