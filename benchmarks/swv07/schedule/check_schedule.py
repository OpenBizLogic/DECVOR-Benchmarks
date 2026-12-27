#!/usr/bin/env python3
"""Check the submitted SWV07 schedule. Python 3.8+, standard library only."""
from collections import deque
from hashlib import sha256
from itertools import combinations
from pathlib import Path
import csv
import json
import sys

ROOT = Path(__file__).resolve().parent
J, M, N, MAKESPAN = 20, 15, 300, 1592
INPUT = "7f7efc0a5c27e49cad98721ed00c7d3ee3a02dab21449177364f4839c818056a"


def check(test, message):
    if not test:
        raise ValueError(message)


def matrix(filename):
    return [list(map(int, line.split())) for line in
            (ROOT / filename).read_text(encoding="ascii").splitlines()]


def main():
    raw = (ROOT / "swv07.json").read_bytes()
    check(sha256(raw).hexdigest() == INPUT, "Input differs from the cited SWV07 instance")
    model = json.loads(raw)
    ops = model["operations"]
    check((model["instance"], model["jobs"], model["machines"], len(ops))
          == ("swv07", J, M, N), "Wrong instance or size")
    duration = [item["duration"] for item in ops]
    by_machine = [dict() for _ in range(M)]
    for i, item in enumerate(ops):
        j, step = divmod(i, M)
        check((item["operation"],item["job"],item["step"],item["option"])
              == (i, j, step, 0), "Unexpected operation index")
        machine = item["machine"]
        check(0 <= machine < M and j not in by_machine[machine] and duration[i] > 0,
              "Invalid route")
        by_machine[machine][j] = i
    text = list(map(int, (ROOT / "swv07.txt").read_text().split()))
    check(text == [J,M]+[v for op in ops for v in (op["machine"],op["duration"])],
          "Numeric transcription differs from benchmark")

    data = json.loads((ROOT / "schedule.json").read_bytes())
    check(set(data) == {"instance", "objective", "starts"} and data["instance"] == "swv07",
          "Unexpected schedule format")
    starts = data["starts"]
    check(type(starts) is list and len(starts) == N
          and all(type(x) is int and x >= 0 for x in starts), "Invalid start times")
    finish = [starts[i] + duration[i] for i in range(N)]
    check(type(data["objective"]) is int and max(finish) == data["objective"] == MAKESPAN,
          "Incorrect makespan")

    arcs = [(e["before"],e["after"]) for e in model["precedences"]]
    check(arcs == [(i,i+1) for i in range(N) if (i+1) % M], "Unexpected precedences")
    for a,b in arcs:
        check(finish[a] <= starts[b], f"Job violation on operations {a} and {b}")
    pair_count = 0
    for task_map in by_machine:
        for a,b in combinations(task_map.values(),2):
            check(finish[a] <= starts[b] or finish[b] <= starts[a],
                  f"Overlap on operations {a} and {b}")
            pair_count += 1
    check(pair_count == 2850, "Missing machine pairs")

    # Reconstruct the earliest feasible times from permutations, without
    # using the submitted start times in the graph calculation.
    orders = matrix("machine_order.txt")
    check(len(orders) == M, "Wrong number of machines")
    for machine,row in enumerate(orders):
        check(sorted(row) == list(range(J)), f"Machine {machine} is not a permutation")
        sequence = [by_machine[machine][j] for j in row]
        arcs.extend(zip(sequence, sequence[1:]))
    children = [[] for _ in range(N)]
    indegree = [0]*N
    for i,j in arcs:
        children[i].append(j)
        indegree[j] += 1
    ready = deque(i for i in range(N) if not indegree[i])
    earliest = [0]*N
    visited = 0
    while ready:
        i = ready.popleft()
        visited += 1
        for j in children[i]:
            earliest[j] = max(earliest[j], earliest[i]+duration[i])
            indegree[j] -= 1
            if not indegree[j]:
                ready.append(j)
    check(visited == N, "Cycle in submitted machine orders")
    check(earliest == starts, "Reconstructed and submitted starts disagree")
    check(len(arcs) == 565, "Missing precedence or machine arc")
    check(matrix("starts.txt") == [starts[j*M:(j+1)*M] for j in range(J)],
          "Start matrix disagrees with schedule")
    with (ROOT / "schedule.csv").open(newline="", encoding="ascii") as f:
        rows = list(csv.reader(f))
    check(rows[0] == "operation job step machine duration start finish".split()
          and len(rows) == 301, "Bad CSV header or length")
    for i, row in enumerate(rows[1:]):
        check(list(map(int,row)) == [i,i//M,i%M,ops[i]["machine"],duration[i],starts[i],finish[i]],
              f"Incorrect CSV record for operation {i}")
    print("PASS  300 operations, 280 job precedences, 2850 machine pairs")
    print("PASS  15 permutations, 565 graph arcs, identical earliest starts")
    print("SWV07 feasible makespan 1592")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, KeyError, TypeError, IndexError) as error:
        sys.exit("FAIL  "+str(error))
