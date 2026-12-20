# cmptrace.py ours mame : compare a -trace from intv with a MAME trace (tracelog R0-R6).
# Interrupts are taken at slightly different times in each, so after a difference both
# are searched ahead for the same state (PC and R0-R6) ; a difference with no state in
# common for WINDOW steps is reported.
import sys,re
WINDOW=4000
def ours(f):
    out=[]
    for l in open(f):
        if l[5:9]=='SDBD': continue
        regs=re.findall(r'R\d=([0-9A-F]{4})',l)
        out.append((int(l[:4],16),tuple(int(v,16) for v in regs[:7]),l.rstrip()))
    return out
def mame(f):
    out=[]
    for l in open(f):
        m=re.match(r'((?:R\d=[0-9A-F]{4} )+)\s*([0-9A-F]{4}):(.*)',l)
        if not m: continue
        regs=re.findall(r'R\d=([0-9A-F]{4})',m.group(1))
        pc=int(m.group(2),16)
        if 'SDBD' not in l and re.search(r'#[0-9A-F]{4},',m.group(3)) and not re.search(r'#[0-9A-F]{4},R',m.group(3)) is None: pass
        out.append((pc,tuple(int(v,16) for v in regs),l.rstrip()))
    return out
def same(x,y): return (x[0]==y[0] or x[0]==y[0]+1) and x[1]==y[1]
a=ours(sys.argv[1]); b=mame(sys.argv[2])
i=j=0; resyncs=0; hard=0; other=[]
while i<len(a) and j<len(b):
    if same(a[i],b[j]): i+=1;j+=1;continue
    # resync : the nearest pair of the same state.
    index={}
    for k in range(j,min(len(b),j+WINDOW)): index.setdefault((b[k][0],b[k][1]),k)
    best=None
    for k in range(i,min(len(a),i+WINDOW)):
        for pc in (a[k][0],a[k][0]-1):
            m=index.get((pc,a[k][1]))
            if m is not None and (best is None or (k-i)+(m-j)<best[0]): best=((k-i)+(m-j),k,m)
        if best and k-i>best[0]: break
    if best and best[0]<WINDOW:
        k,m=best[1],best[2]
        recent=set(x[0] for x in a[max(0,i-40):i+1])|set(x[0] for x in b[max(0,j-40):j+1])|set(range(0x1014,0x101D))
        loop=all(x[0] in recent or x[0]-1 in recent for x in a[i:k+1]) and all(x[0] in recent for x in b[j:m+1])
        if any(x[0]==0x1004 for x in a[i:k+1]) or any(x[0]==0x1004 for x in b[j:m+1]) or loop:
            resyncs+=1;i,j=k,m;continue
        other.append((i,j,k,m));i,j=k,m;continue
    hard+=1
    print('difference at ours line',i,'mame line',j)
    for k in range(max(0,i-5),i+3): print(' ours:',a[k][2]) if k<len(a) else None
    for k in range(max(0,j-5),j+3): print(' mame:',b[k][2]) if k<len(b) else None
    break
for (i0,j0,k,m) in other[:3]:
    print('resync with no interrupt : ours',i0,'-',k,' mame',j0,'-',m)
    for t in range(i0-2,min(k,i0+4)): print('  ours:',a[t][2])
    for t in range(j0-2,min(m,j0+4)): print('  mame:',b[t][2])
print('resyncs with no interrupt',len(other))
print('compared',i,'/',len(a),'ours,',j,'/',len(b),'mame ; resyncs',resyncs,'; differences',hard)
