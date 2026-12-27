# SWV07 | Feasible schedule of 1,592

Run the following command in the directory containing this file.

```sh
python3 -B check_schedule.py
```

Python 3.8 or newer suffices. The checker uses only the standard library. A successful run ends with `SWV07 feasible makespan 1592` and exits with status zero. The [JSPLib benchmark](https://scheduleopt.github.io/benchmarks/jsplib) consulted on 27 December 2026 lists an upper bound of 1,594 for this instance. The proposed schedule finishes two time units earlier. Its global optimality remains open.

## Reading the schedule

All indices are **zero-based**. Times are integer units of the original instance. Each operation occupies the half-open interval from its start up to its finish, so a machine can begin the next operation exactly when the previous operation ends.

| File | Layout |
|---|---|
| schedule.json | The 300 starts follow the operation identifiers in swv07.json. The index is 15 × job + step. |
| schedule.csv | One row per operation, with route step, assigned machine, duration, start and finish. |
| starts.txt | Twenty rows in job order. Each row gives the 15 starts in that job's route order. |
| machine_order.txt | Fifteen rows in machine order. Each row gives the 20 job identifiers in execution order. |
| swv07.json | Unmodified ScheduleOpt input, pinned by SHA-256. |
| swv07.txt | Numeric input. First line gives job and machine counts. Each following line gives a job's ordered machine and duration pairs. |

## What the check establishes

The checker reads all processing times from the original input, enforces nonnegative starts, checks each of 280 job precedences and tests all 2,850 pairs on shared machines for overlap. The final operation of job 0 starts at 1,532 and takes 60 time units. No operation finishes later.

For a second check, it builds a graph solely from the job routes and the machine permutations. The graph has 300 vertices, 280 job arcs and 285 machine arcs. Topological evaluation must visit every vertex and reproduce each start time exactly. This computes the earliest possible times for the supplied machine orders. Other orders might finish sooner.

The compact JSON array of the 300 starts alone, with no spaces or newline, has SHA-256 `a6a1e0615b630dda577f7e3ffcbce56d2fe891658d7c9140b734926fc9056930`. See ATTRIBUTION.md and LICENSE for the benchmark provenance.
