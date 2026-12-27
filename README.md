# DECVOR Benchmarks

**Benchmark results and independent verification materials**  
Mathew Goonewardena

This repository publishes results obtained with DECVOR. Each result comes with the benchmark input, evidence for the reported bounds, and instructions for checking the evidence independently. The DECVOR solver and its search code remain private.

## SWV07 · Job-shop scheduling

The goal is to finish 300 operations across 20 jobs and 15 machines as early as possible. The proposed bounds put the minimum completion time between **1,542 and 1,592**. The exact optimum remains open.

| Bound | JSPLib on 27 December 2026 | Proposed | Evidence |
|---|---:|---:|---|
| Upper | 1,594 | **1,592** | [A feasible schedule for all 300 operations](benchmarks/swv07/schedule/schedule.csv) |
| Lower | 1,541 | **1,542** | [A certificate covering 12 exhaustive cases](benchmarks/swv07/lower_bound/CASES.md) |

Together these results narrow the gap from 53 to 50 time units. Each bound can be reviewed independently. DECVOR found the schedule using a specialized search initialized with earlier schedules on the [original SWV07 instance](https://github.com/ScheduleOpt/benchmarks/blob/d2579cdede1fa3db16d91819d9adc5ab75fbc966/jobshop/instances/json/swv07.json).

### Check the upper bound

From the repository root, run the following command with Python 3.8 or later.

```sh
python3 -B benchmarks/swv07/schedule/check_schedule.py
```

The checker tests job precedence and machine conflicts, then reconstructs every start time from the machine orders. A successful run ends with `SWV07 feasible makespan 1592`.

### Check the lower bound

The [proof specification](benchmarks/swv07/lower_bound/PROOF.md) describes how the certificate rules out completion by 1,541. Full replay requires the 12 compressed proof files in `SWV07_Public_Submission.zip`. The [verification guide](benchmarks/swv07/README.md) gives the commands, system requirements and checksums.

### Result files

The [SWV07 release](https://github.com/OpenBizLogic/DECVOR-Benchmarks/releases) groups two downloads.

| Archive | Contents |
|---|---|
| `SWV07_1592_Public.zip` | Schedule, input and standalone Python checker |
| `SWV07_Public_Submission.zip` | All of the above, plus the lower-bound certificate, proof specification and verification tools |

## Sources

Storer, Wu and Vaccari introduced the [benchmark family](https://doi.org/10.1287/mnsc.38.10.1495) in 1992. The comparison uses the [JSPLib table](https://scheduleopt.github.io/benchmarks/jsplib) consulted on 27 December 2026. The [benchmark attribution](benchmarks/swv07/schedule/ATTRIBUTION.md) identifies the source and CC BY-SA 4.0 terms for the instance and its adaptations.

## AI use

Astra 6.3 assisted with the research. AI tools helped draft the JSPLib submission, and a separate AI agent reviewed that draft. Reviewers can verify the results without access to DECVOR or any AI model.
