# Writes the scripts for pad_test.inc and the answers they must give.
P=dict(up=0x10,down=0x20,left=0x40,right=0x80,back=4,start=8,east=0x100,south=1,north=0x200,west=2,l1=0x400,r1=0x800)
out=[];want=[]
def w(n): out.append(f"wait {n}")
def log(t,pad,menu): out.append(f"log {t}"); want.append((t,pad,menu))
def tap(b,n=30): out.append(f"down {b}"); w(8); out.append(f"up {b}"); w(n)
def trig(a,on): out.append(f"axis {a} {32767 if on else -32768}")
def hold(t,name,pad):
    if isinstance(name,int): trig(name,1); w(6); log(t,pad,0); trig(name,0)
    else: out.append(f"down {name}"); w(6); log(t,pad,0); out.append(f"up {name}")
    w(6)
def openm(sel="back",start="start"):
    if isinstance(sel,int): trig(sel,1)
    else: out.append("down "+sel)
    out.append("down "+start); w(75); log("menu after a second of Select + Start",None,1)
    if isinstance(sel,int): trig(sel,0)
    else: out.append("up "+sel)
    out.append("up "+start); w(20)
def topads():
    for _ in range(3): tap("down")
    tap("south"); tap("down"); tap("south")
def leave():
    for _ in range(3): tap("east")
    log("menu closed with B",0,0)
def save(n):
    open(n+".txt","w").write("\n".join(out)+"\n"); open(n+".want","w").write("\n".join(f"{t}|{'' if p is None else format(p,'04x')}|{m}" for t,p,m in want)+"\n"); out.clear(); want.clear()
NEW=dict(P); 
for k in("south","back"): NEW[k]=0
NEW.update({4:1,5:4,"r3":0x100,"east":0,"west":0x200,"north":2})
# 1: standard buttons, menu, change five, use them, unplug and plug
w(200)
for b,v in P.items(): hold("standard "+b,b,v)
out.append("down back"); w(6); out.append("down l3"); w(10); log("menu after Select + L3",None,1); out+= ["up l3","up back"]; w(20); tap("east"); log("closed",0,0)
openm(); topads(); out.append("shot pads_before")
for _ in range(7): tap("down")
tap("south"); out.append("shot ask"); trig(4,1); w(10); trig(4,0); w(30)      # B = L2
tap("up"); tap("south"); tap("r3")                                         # A = R3
tap("up"); tap("up"); tap("south"); trig(5,1); w(10); trig(5,0); w(30)     # Select = R2
for _ in range(4): tap("down")
tap("south"); tap("west")                                                 # X = X/Square, Y gets the old one
out.append("shot pads_after"); tap("east"); out.append("shot controls"); tap("east"); tap("east"); log("menu closed",0,0)
for b,v in NEW.items(): hold(f"changed {b}",b,v)
openm(5); tap("start"); log("closed with Start",0,0)
trig(5,1); w(6); out.append("down l3"); w(10); log("menu after new Select + L3",None,1); trig(5,0); out.append("up l3"); w(20); tap("east"); log("closed",0,0)
out.append("gone"); w(40); out.append("plug"); w(40); hold("after unplugging, L2",4,1); hold("after unplugging, up","up",0x10)
out.append("plug2"); w(40)
hold("second controller L2",4,1); hold("second controller north","north",2); hold("second controller up","up",0x10)
out.append("axis 1 32767"); w(6); log("second controller stick",0x20,0); out.append("axis 1 0"); w(6)
trig(5,1); w(6); out.append("down l3"); w(10); log("menu from the second controller",None,1); trig(5,0); out.append("up l3"); w(20); tap("east"); log("closed",0,0)
out.append("use 1"); hold("first controller still L2",4,1); out.append("gone"); w(40); out.append("use 2"); hold("second alone L2",4,1)
save("one")
# 2: a new start keeps them; stick; dead zone; standard buttons back
w(200)
for b,v in NEW.items(): hold(f"next start {b}",b,v)
out.append("axis 1 13000"); w(6); log("stick 40% down, dead zone 10%",0x20,0); out.append("axis 1 0"); w(6)
openm(5)
for _ in range(3): out.append("axis 1 32767"); w(10); out.append("axis 1 0"); w(20)
tap("south"); tap("down"); tap("down")
for _ in range(10): tap("right",12)
out.append("shot dead"); tap("up"); tap("south"); tap("up"); tap("up"); tap("south"); out.append("shot standard"); leave()
out.append("axis 1 13000"); w(6); log("stick 40% down, dead zone 60%",0,0); out.append("axis 1 32767"); w(6); log("stick full down",0x20,0); out.append("axis 1 0"); w(6)
for b,v in P.items(): hold("standard again "+b,b,v)
openm(); tap("down"); tap("down"); tap("right"); tap("east"); log("volume changed, closed",0,0)
save("two")
# 3: and again after another start
w(200)
for b,v in P.items(): hold("third start "+b,b,v)
out.append("axis 1 13000"); w(6); log("third start, stick 40%, dead zone 60%",0,0); out.append("axis 1 0"); w(6)
openm()
for _ in range(3): tap("down")
tap("south"); tap("down"); tap("down")
for _ in range(8): tap("left",12)
out.append("shot dead3"); leave()
out.append("axis 1 13000"); w(6); log("stick 40%, dead zone now 20%",0x20,0); out.append("axis 1 0"); w(6)
save("three")
