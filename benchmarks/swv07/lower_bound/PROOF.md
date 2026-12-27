# What a verifier must establish

## Feasibility question

Can all 300 operations finish by H = 1541? Each operation runs once, continuously, on its specified machine, for the positive processing time in the instance. Starts are nonnegative, operations follow each job's given route and intervals on a machine are disjoint. Touching endpoints are allowed. The makespan is the latest completion. There are no new release dates, setup times, buffers, calendars or tolerances.

A feasible schedule orders all operations on each machine. The directed graph of those orders and job chains must be acyclic because time strictly increases along its arcs. For any such feasible ordering, start each operation as soon as all predecessors have finished. Induction in topological order gives integer times no later than the original times. Therefore ruling out integer schedules at H rules out real schedules there as well. Every feasible ordering has an integer earliest makespan. Once 1541 is excluded, no schedule can finish strictly before 1542.

## Input and cover

The first three fields of swv07.dat are 20, 15 and 1541. They are followed by machine and duration pairs in job and route order. verify.py checks all 300 operations and all 280 direct precedences against the upstream JSON and pins both files by SHA-256. Each job visits each machine once. Benchmark operation identifiers follow route order. The certificate uses a separate zero-based index i = 20 × machine + job.

Write sᵢ for the start, pᵢ for the duration and uᵢ = H − sᵢ − pᵢ for the time after completion. Both sᵢ and uᵢ are nonnegative. A positive integer a = 2048 v + k encodes the inequality sᵢ ≥ k if v = i, or uᵢ ≥ k if v = i + 300, with 1 ≤ k ≤ H − pᵢ. Its exact integer negation uses the other direction and k′ = H − pᵢ − k + 1. An internal node in partition.json chooses that inequality on the yes edge and its exact negation on the no edge. Start each leaf check from its own path of assumptions. The 11 binary decisions cover all integer possibilities in 12 leaves.

## Trace grammar

To inspect one trace as plain text, compile the decoder and direct its output to a file.

```sh
g++ -std=c++17 -O3 decode.cpp -o /tmp/swv07-decode
/tmp/swv07-decode < case12.pack > /tmp/case12.proof
sha256sum /tmp/case12.proof
```

Compare the last digest with raw_sha256 in case12.info.json. Each ASCII row contains space-separated integers ending in a zero and LF.

* A positive row is a conjunction of encoded inequalities. Temporarily enforce all its terms on top of the established facts. The result must propagate to contradiction. Discard the temporary assumptions, then record the conjunction as forbidden. Number these rows starting from 1 within the leaf.
* A negative row gives negated row numbers of earlier exclusions that can be discarded. This saves memory. The numbering of positive rows stays fixed. All established logical consequences remain valid. Keeping obsolete exclusions is also sound.
* A leaf is closed once a contradiction follows using its path assumptions and established facts alone. An end of file, an invalid deduction, a resource limit or a contradiction requiring extra unproved assumptions cannot close a leaf. Only the prefix through the unconditional contradiction is needed. A few traces can contain surplus rows after closure.

## Verification rules

In forward time let rᵢ be a lower bound on sᵢ and qᵢ a lower bound on uᵢ. In reverse time exchange these roles and reverse each job route. The same single-machine arguments apply in either direction. Only increase bounds. The following deductions suffice.

1. A bound rᵢ + pᵢ + qᵢ > H gives a contradiction. If j follows i on its job, raise rⱼ to at least rᵢ + pᵢ. Apply the reverse version to the remaining times.
2. If all terms in a forbidden conjunction hold, there is a contradiction. If all but one hold, enforce the integer complement of the remaining term.
3. For a set S on one machine, let C(S) be the earliest completion ignoring other constraints. Sort by nondecreasing release r and update t ← max(t, rᵢ) + pᵢ from t = 0. The result equals the largest release plus corresponding suffix workload over all suffixes in this order. Every schedule needs at least that much time. The release-order schedule attains it.
4. If rᵢ + pᵢ + pⱼ + qⱼ > H, operation i cannot precede j on their machine. Collect all such j distinct from i and raise rᵢ to C of that set if larger.
5. For each distinct tail threshold c form S = {j on the machine with qⱼ ≥ c}. Every member must finish by D = H − c. If C(S) > D there is a contradiction. For i outside S, if C(S ∪ {i}) > D then i must follow every member of S. Otherwise i would finish before some member and the whole union would finish by D. Raise rᵢ to at least C(S). The implementation can also use a lower bound on C(S ∪ {i}) from the release-order prefix, insertion of i and the remaining workload.
6. For i in S take T = {j in S with rⱼ + pⱼ > rᵢ}. If rᵢ + Σⱼ∈T pⱼ > D, i cannot run first among T. If it did, all of T would have to run in the interval from rᵢ to D. Thus some other member of T precedes i. Raise rᵢ to at least the smallest rⱼ + pⱼ among those other members. If there is no such member there is a contradiction.

All exclusions are conditional on the current leaf. Propagation under a trial row starts from established facts and each deduction preserves feasibility under those assumptions. A contradiction therefore certifies the new exclusion. Induction over the checked rows establishes each leaf. Combining both children of each split establishes infeasibility at the root.

## Parallel replay

Each parallel segment rebuilds its prefix as provisional assumptions, then tests every assigned row. The driver accepts a segment only after the consecutive preceding segments justify its entire assumed prefix, starting with an empty prefix. It checks the identity of the decoded file before and after replay. A segment executable alone never proves the full cover. The scalar verifier always tests from the beginning of the leaf.
