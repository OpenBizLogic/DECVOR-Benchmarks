"""Reassemble the SWV07 archive and verify both ZIPs with the standard library."""
import hashlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
FULL = HERE / "SWV07_Public_Submission.zip"
SMALL = HERE / "SWV07_1592_Public.zip"
CHECKSUMS = {name: digest for digest, name in
             (line.split() for line in (HERE.parent / "RELEASE_SHA256SUMS").read_text().splitlines())}


def verify(archive):
    digest = hashlib.sha256()
    with archive.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    if digest.hexdigest() != CHECKSUMS[archive.name]:
        raise ValueError(f"SHA-256 mismatch for {archive.name}")
    print(f"{archive.name} OK")


def main():
    verify(SMALL)
    if FULL.exists():
        verify(FULL)
        return
    parts = [HERE / "parts" / f"{FULL.name}.part{i:03d}" for i in range(1, 35)]
    for part in parts:
        if not part.is_file():
            raise FileNotFoundError(f"Missing archive part {part.name}")
    with FULL.open("xb") as dest:
        try:
            for part in parts:
                with part.open("rb") as src:
                    for block in iter(lambda: src.read(1024 * 1024), b""):
                        dest.write(block)
            dest.flush()
            verify(FULL)
        except BaseException:
            dest.close()
            FULL.unlink()
            raise


if __name__ == "__main__":
    main()
