# DECVOR Benchmarks

Benchmark results, solution certificates and independent verification tools for optimization problems solved with DECVOR.

**Mathew Goonewardena**

This repository publishes the evidence behind each result. The DECVOR solver and its search code remain private. You can check the reported results without installing DECVOR.

## Benchmark index

Each row links to one instance. Its folder contains the input, results, verification instructions and source attribution.

| Problem class | Instance | Objective | Reference bounds | Proposed bounds | Status | Dataset DOI |
|---|---|---|---:|---:|---|---|
| Job-shop scheduling | [SWV07](benchmarks/swv07/) | Minimize makespan | 1,541–1,594 | **1,542–1,592** | Proposed for review | [10.5281/zenodo.25699914](https://doi.org/10.5281/zenodo.25699914) |

For minimization problems, a feasible solution sets an upper bound. A lower bound rules out objective values below it. When the two bounds coincide, they establish the optimum.

## Check a result

Open the instance in the index and follow its verification guide. Each guide identifies the comparison source and date, describes the evidence for each claim, and lists the software needed to check it.

For a quick example, check the [SWV07 schedule](benchmarks/swv07/schedule/) from the repository root with Python 3.8 or later.

```sh
python3 -B benchmarks/swv07/schedule/check_schedule.py
```

A successful check ends with `SWV07 feasible makespan 1592`. The [SWV07 guide](benchmarks/swv07/) explains how to verify the lower bound separately.

## About DECVOR

DECVOR stands for Decomposition, Verification, Optimization and Reformulation. It is the optimization engine used to obtain the results in this collection. Each instance documents the methods used for that result, the benchmark license and any AI assistance.
