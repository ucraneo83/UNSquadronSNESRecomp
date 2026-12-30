import re,sys
n=sys.argv[1]; want=[l.rstrip("\n").split("|") for l in open(n+".want")]
got=re.findall(r"^PT (.{44}) pad=(\w+) menu=(\d)",open(n+".log",errors="replace").read(),re.M); bad=0
for i,(t,p,m) in enumerate(want):
    g=got[i] if i<len(got) else ("missing","","")
    if g[0].strip()!=t or (p and g[1]!=p) or g[2]!=m: bad+=1; print("  WRONG",t,"wanted",p or "any",m,"got",g)
print(f"{n}: {len(want)-bad} of {len(want)} right")
