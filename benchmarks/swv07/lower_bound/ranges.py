#!/usr/bin/env python3
"""Parallel replay by induction on proof rows. Use on closed, immutable proof files."""
import hashlib, subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from time import monotonic

def snapshot(p):
    stat=p.stat()
    return stat.st_dev,stat.st_ino,stat.st_size,stat.st_mtime_ns

def identity(p):
    h=hashlib.sha256();rows=0;last=b'\n'
    with p.open('rb') as src:
        for b in iter(lambda: src.read(1<<20),b''):
            h.update(b)
            rows+=b.count(b'\n')-(last+b).count(b'\n-')
            last=b[-1:]
    if last!=b'\n' or rows<1:raise ValueError('Proof must be a completed sequence of rows')
    return rows,h.hexdigest()

def replay(data,proof,horizon,assumptions,workers,exe):
    started=monotonic()
    proof=Path(proof).resolve()
    initial=snapshot(proof)
    count,digest=identity(proof)
    workers=min(count,workers)
    if workers<1:raise ValueError('Need positive worker count')
    def part(i):
        start=count*i//workers
        end=count*(i+1)//workers
        cmd=[str(exe),str(horizon),str(proof),str(start),str(end),*map(str,assumptions)]
        out=subprocess.run(cmd,input=data,stdout=subprocess.PIPE,check=True)
        label,a,b,offset,cpu=out.stdout.decode('ascii').strip().split()
        if label not in {'RANGE','CONTRADICTION'} or int(a)!=start or not 0<=int(b)<=end:
            raise ValueError('Unexpected checker result')
        if label=='RANGE' and int(b)!=end:
            raise ValueError('Incomplete range')
        return dict(first=start+1,last=int(b),contradiction=(label=='CONTRADICTION'),
                    bytes_read=int(offset),cpu_seconds=float(cpu))
    with ThreadPoolExecutor(max_workers=workers) as pool:
        pieces=list(pool.map(part,range(workers)))
    if snapshot(proof)!=initial or identity(proof)!=(count,digest):
        raise ValueError('Proof file changed during replay')
    # Every worker accepted each row through its starting offset only as
    # an assumption. We may use a worker's result only after establishing
    # all of its assumed rows. The first worker assumes zero rows.
    covered=0
    for row in pieces:
        if row['first']!=covered+1:
            raise ValueError('Gap in RUP validation')
        if row['last']<covered:
            raise ValueError('Premature contradiction inside a skipped prefix')
        covered=row['last']
        if row['contradiction']:
            return dict(verified=True,horizon=horizon,assumptions=list(assumptions),
                        model_sha256=hashlib.sha256(data).hexdigest(),proof_sha256=digest,
                        checked_rows=covered,terminal_prefix_bytes=row['bytes_read'],
                        workers=workers,elapsed_seconds=round(monotonic()-started,4),ranges=pieces)
    raise ValueError('No unconditional contradiction in the requested case')

