#!/usr/bin/env python3
"""Check a complete binary refutation tree for SWV07 at horizon 1541."""
from pathlib import Path
from hashlib import sha256
HERE=Path(__file__).resolve().parent
DAT=HERE/'swv07.dat'
if sha256(DAT.read_bytes()).hexdigest()!='b19d8409c059a65bde96442ec268bbe8bdc994d9384a54b67913a4539ed65c50':
    raise ValueError('wrong SWV07 instance file')
values=list(map(int,DAT.read_text().split()))
n,m,H=values[:3]
if (n,m,H)!=(20,15,1541) or len(values)!=3+2*n*m:
    raise ValueError('unexpected shape')
N=n*m;P=[0]*N;S=2048
for k,(a,t) in enumerate(zip(values[3::2],values[4::2])):
    i=a*n+k//m
    if t<1 or not 0<=a<m or P[i]:raise ValueError('invalid operation')
    P[i]=t

def opposite(a):
    if type(a) is not int:raise TypeError('non-integer split')
    v,t=divmod(a,S)
    if not 0<=v<2*N or not 1<=t<=H-P[v%N]:raise ValueError('out-of-range split')
    return (v+N if v<N else v-N)*S + H-P[v%N]-t+1

def leaves(q,assumptions=()):
    if type(q) is str:
        path=HERE/q
        if path.parent.resolve()!=HERE or not q.endswith('.proof'):
            raise ValueError('invalid proof path')
        yield path,assumptions
        return
    if type(q) is not dict or set(q)!={'split','yes','no'}:
        raise ValueError('tree must contain both children of every split')
    a=q['split'];b=opposite(a)
    if opposite(b)!=a:raise ValueError('bad complement')
    yield from leaves(q['yes'],assumptions+(a,))
    yield from leaves(q['no'],assumptions+(b,))

