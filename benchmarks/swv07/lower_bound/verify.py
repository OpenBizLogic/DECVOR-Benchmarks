"""Replay SWV07 branch refutations. Only an exhaustive verified partition suffices."""
import argparse, hashlib, json, subprocess, tempfile, sys
sys.dont_write_bytecode=True
from pathlib import Path
from verify_tree import leaves,DAT
here=Path(__file__).resolve().parent
def digest(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--fast',action='store_true',help='Build AVX-512BW verifier for suitable processors')
 p.add_argument('--workers',type=int,default=1,help='Parallel segments per leaf, requires --fast')
 p.add_argument('--branch',help='Only replay one named branch')
 mode=p.add_mutually_exclusive_group()
 mode.add_argument('--digests-only',action='store_true')
 mode.add_argument('--decode-only',action='store_true')
 args=p.parse_args()
 if args.workers<1 or (args.workers>1 and not args.fast):p.error('Use --fast with multiple workers')
 if not args.branch and args.digests_only:
  print('Checking all 12 compressed file hashes')
 if not __debug__:raise ValueError('Use Python without -O')
 d=json.loads((here/'swv07.json').read_text())
 if digest(here/'swv07.json')!='7f7efc0a5c27e49cad98721ed00c7d3ee3a02dab21449177364f4839c818056a':raise ValueError('instance mismatch')
 a=list(map(int,DAT.read_text().split()))
 assert (d['jobs'],d['machines'],1541)==tuple(a[:3])==(20,15,1541)
 assert a[3:]==[v for op in d['operations'] for v in (op['machine'],op['duration'])]
 assert [(op['job'],op['step'],op['operation']) for op in d['operations']]==[(k//15,k%15,k) for k in range(300)]
 assert [(edge['before'],edge['after']) for edge in d['precedences']]==[(k,k+1) for k in range(300) if (k+1)%15]
 frontier=list(leaves(json.loads((here/'partition.json').read_text())))
 ids=[path.stem for path,_ in frontier]
 if ids!=[f'case{i:02d}' for i in range(1,13)] or any(path.name!=path.stem+'.proof' for path,_ in frontier):raise ValueError('unexpected certificate tree')
 closed=0
 if args.branch and args.branch not in ids:p.error('Unknown branch')
 with tempfile.TemporaryDirectory() as folder:
  tmp=Path(folder);dec=tmp/'decode';exe=tmp/'checker'
  if not args.digests_only:
   subprocess.run(['g++','-O3','-std=c++17',here/'decode.cpp','-o',dec],check=True)
   if not args.decode_only:
    src=here/('ranges.cpp' if args.fast else 'split_proof.cpp')
    if args.fast:
     import ranges
    opt=['-march=native'] if args.fast else []
    subprocess.run(['g++','-std=c++17','-O3',*opt,src,'-o',exe],check=True)
  for path,assumptions in frontier:
   k=path.stem
   if args.branch and args.branch!=k:continue
   print('Branch',k,'assumptions',*assumptions,flush=True)
   packed=here/(k+'.pack')
   if not packed.exists():
    raise FileNotFoundError('Missing proof for '+k)
   meta=json.loads((here/(k+'.info.json')).read_text())
   if meta['packed']!=packed.stat().st_size or meta['packed_sha256']!=digest(packed):raise ValueError('packed trace digest')
   if args.digests_only:continue
   raw=tmp/(k+'.proof')
   with packed.open('rb') as f,raw.open('wb') as g:
    subprocess.run([dec],stdin=f,stdout=g,check=True)
   if raw.stat().st_size!=meta['bytes'] or digest(raw)!=meta['raw_sha256']:raise ValueError('decoded trace digest')
   print('Decoded',k,meta['bytes'],'bytes',flush=True)
   if not args.decode_only:
    if args.fast:
     result=ranges.replay(DAT.read_bytes(),raw,1541,assumptions,args.workers,exe)
     if not result['verified'] or result['proof_sha256']!=meta['raw_sha256'] or not 0<=result['checked_rows']<=meta['rows']:raise ValueError('Incomplete logical replay')
     print('Checked',k,result['checked_rows'],'rows and reached contradiction',flush=True)
    else:
     with DAT.open('rb') as f:
      subprocess.run([exe,'1541',raw,*map(str,assumptions)],stdin=f,check=True)
    closed+=1
   raw.unlink()
 if args.digests_only or args.decode_only:print('Data checks only. No logical proof replay performed.')
 elif closed==len(frontier):print('EXHAUSTIVE VERIFIED COVER. SWV07 has no schedule at horizon 1541. Lower bound 1542.')
 else:print('Verified',closed,'of',len(frontier),'leaves in this invocation. No unconditional conclusion follows from this partial replay.')
if __name__=='__main__':main()
