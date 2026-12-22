"""Time (us) and flash cache misses a block by function, both cores:  misses.py PROFILE APP.sym [LINES] [MS]   (tools/profile/profile.sh)"""
import sys,collections,bisect,re
ms=float(sys.argv[4]) if len(sys.argv)>4 else 600
blocks=ms/0.7256
S=[]
def load(f,base,tag):
    for l in open(f,errors="replace"):
        m=re.match(r"([0-9a-f]{8}) (.{7}) (\S+)\s+([0-9a-f]{8}) (?:\.hidden )?(\S+)",l)
        if not m: continue
        a,fl,sec,sz,n=m.groups()
        if sec not in(".text",".hot_text",".ram_text") or "d" in fl or int(sz,16)==0: continue
        S.append((int(a,16)+base,int(sz,16),tag+n,"F" in fl))
load(sys.argv[2],0,"")
base=0x2093000   # the instruments one after another from here, each in whole 4 KB sectors, in the order they are put in (flash.py: by name)
for n in("dfam","mops","nebel","plaits","taurus"):
    f=f"build/fune-src/build/fm1/plugins/{n}.work/{n}.sym"; load(f,base,n+":")
    end=max(s[0]+s[1] for s in S if s[2].startswith(n+":")); base+=(end-base+0xFFF)//0x1000*0x1000
S.sort(); K=[s[0] for s in S]
def who(a,line=False):
    i=bisect.bisect_right(K,a)-1
    if i>=0 and a<S[i][0]+S[i][1]: return S[i][2]
    if line and i+1<len(S) and S[i+1][0]<a+64: return S[i+1][2]
    return f"?{a>>12:x}"
T=[collections.Counter(),collections.Counter()]; M=collections.Counter(); L=collections.defaultdict(set); tot=[0,0]; mt=[0,0]
P=[collections.defaultdict(set) for _ in(0,1)]
for l in open(sys.argv[1]):
    c,a,n=l.split(); a=int(a,16); n=int(n)
    if c[0]=="m":
        w=who(a,True); M[w]+=n; L[w].add(a); mt[int(c[1])]+=n
    else: T[int(c)][who(a)]+=n; tot[int(c)]+=n
us=lambda n:n*8/320/blocks
print("total us/block core0 %.0f core1 %.0f; misses/block core0 %.1f core1 %.1f"%(us(tot[0]),us(tot[1]),mt[0]/blocks,mt[1]/blocks))
sz={s[2]:s[1] for s in S}
A=T[0]+T[1]
for w in set(M): A.setdefault(w,0) if hasattr(A,"setdefault") else 0
key=sorted(A,key=lambda w:-us(A[w]))[:int(sys.argv[3]) if len(sys.argv)>3 else 70]
print("%-34s %6s %6s %6s %6s %5s"%("function","size","us c0","us c1","miss","lines"))
for w in key: print("%-34s %6d %6.1f %6.1f %6.1f %5d"%(w[:34],sz.get(w,0),us(T[0][w]),us(T[1][w]),M[w]/blocks,len(L[w])))
print("-- most misses"); 
for w,n in M.most_common(45): print("%-34s %6d miss %6.1f lines %d"%(w[:34],sz.get(w,0),n/blocks,len(L[w])))
