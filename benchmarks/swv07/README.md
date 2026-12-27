# Verifying SWV07

You can check either proposed bound independently. The schedule is small enough to check directly in this repository. To replay the lower bound, use the complete release archive.

## Upper bound of 1,592

Run `python3 -B schedule/check_schedule.py` from this directory. The [schedule guide](schedule/README.md) explains the input formats and the checks on all 300 operations. The same files are available separately in `SWV07_1592_Public.zip`.

## Lower bound of 1,542

The [case inventory](lower_bound/CASES.md) records the earlier local replay through 47,627,189 positive proof rows. The [proof specification](lower_bound/PROOF.md) defines the deductions. The source files here allow inspection. For a complete replay, extract `SWV07_Public_Submission.zip` to a fresh directory and run the following commands from its root on Linux.

```sh
sha256sum -c SHA256SUMS
python3 -B lower_bound/verify.py
```

Allow several hours, multiple GB of RAM and at least 1.5 GB of free temporary space. Use Python 3.11 or later with assertions enabled and GNU g++ with C++17 support. The archive includes an optional parallel verifier. The full check must confirm that all 12 cases end in contradiction. A checksum check alone establishes file integrity.

## Archive integrity

Compare each downloaded archive with [RELEASE_SHA256SUMS](RELEASE_SHA256SUMS) before extracting it. With both archives and the checksum file in the same directory, run `sha256sum -c RELEASE_SHA256SUMS`.

## Data sources

See the [schedule attribution](schedule/ATTRIBUTION.md) and [certificate attribution](lower_bound/ATTRIBUTION.md) for the original benchmark and the two numeric transcriptions.
