# SWV07 · Job-shop scheduling

[All benchmarks](../../README.md) · Mathew Goonewardena · DECVOR

SWV07 asks how soon 20 jobs can finish on 15 machines. Each job follows a fixed route. The proposed bounds place the minimum makespan between **1,542 and 1,592** time units. The exact optimum remains open.

| Bound | JSPLib on 27 December 2026 | Proposed | Evidence |
|---|---:|---:|---|
| Upper | 1,594 | **1,592** | [A feasible schedule for all 300 operations](schedule/schedule.csv) |
| Lower | 1,541 | **1,542** | [A certificate covering 12 exhaustive cases](lower_bound/CASES.md) |

Together these results narrow the gap from 53 to 50 time units. Each claim can be reviewed independently.

## Check the upper bound

DECVOR found this schedule using a specialized search initialized with earlier schedules on the [original SWV07 instance](https://github.com/ScheduleOpt/benchmarks/blob/d2579cdede1fa3db16d91819d9adc5ab75fbc966/jobshop/instances/json/swv07.json).

From the repository root, run the following command with Python 3.8 or later.

```sh
python3 -B benchmarks/swv07/schedule/check_schedule.py
```

The checker tests all 280 job precedences and 2,850 pairs of operations on shared machines. It then reconstructs every start time from the machine orders. A successful run ends with `SWV07 feasible makespan 1592`. See the [schedule guide](schedule/) for the data formats.

## Dataset and citation

Goonewardena, M. (2026). *Improved Upper and Lower Bounds for the SWV07 Job-Shop Scheduling Problem Using DECVOR* (Version 1.0.0) [Dataset]. Zenodo. [10.5281/zenodo.25699914](https://doi.org/10.5281/zenodo.25699914)

## Verification archives

Zenodo hosts the [complete archive as a single ZIP](https://zenodo.org/records/25699914/files/SWV07_Public_Submission.zip?download=1) and the [schedule-only ZIP](https://zenodo.org/records/25699914/files/SWV07_1592_Public.zip?download=1). To use the single ZIP with the commands below, save it in `benchmarks/swv07/archives/`. The repository also includes both results for offline use.

| File | Contents |
|---|---|
| [SWV07_1592_Public.zip](archives/SWV07_1592_Public.zip) | Schedule, input and Python checker, 21 KB |
| [SWV07_Public_Submission.zip in 34 parts](archives/parts/) | Schedule, all 12 compressed proof traces, verification code and proof specification, 333 MB |

From the repository root, run the following command with Python 3.8 or later. On Windows, use `py -3` in place of `python3`.

```sh
python3 benchmarks/swv07/archives/restore.py
```

The [restore script](archives/restore.py) joins the 34 parts, writes the full ZIP in `benchmarks/swv07/archives/` and verifies both ZIPs against the [recorded SHA-256 values](RELEASE_SHA256SUMS). If the full ZIP already exists, it checks that file without overwriting it. Allow 333 MB of free space for assembly.

## Check the lower bound

The [proof specification](lower_bound/PROOF.md) explains how the certificate excludes completion by 1,541. The [case inventory](lower_bound/CASES.md) records the earlier local replay through 47,627,189 positive proof rows. File hashes verify integrity. Establishing the bound requires a complete replay through contradiction in all 12 cases.

After checking the archives, start at the repository root on Linux with Python 3.11 or later and GNU g++ with C++17 support.

```sh
unzip benchmarks/swv07/archives/SWV07_Public_Submission.zip -d swv07-replay
cd swv07-replay
sha256sum -c SHA256SUMS
python3 -B lower_bound/verify.py
```

Allow several hours, multiple GB of RAM and at least 1.5 GB of free temporary space in addition to the extracted files. Leave Python assertions enabled. The archive includes an optional parallel verifier.

## Sources and AI use

Storer, Wu and Vaccari introduced the [benchmark family](https://doi.org/10.1287/mnsc.38.10.1495) in 1992. The historical bounds come from [JSPLib](https://scheduleopt.github.io/benchmarks/jsplib). The [schedule attribution](schedule/ATTRIBUTION.md) and [certificate attribution](lower_bound/ATTRIBUTION.md) identify the input and CC BY-SA 4.0 terms for the benchmark and its adaptations.

Astra 6.3 assisted with the research. AI tools helped draft the JSPLib submission, and a separate AI agent reviewed that draft. Reviewers can verify the results without access to DECVOR or any AI model.
