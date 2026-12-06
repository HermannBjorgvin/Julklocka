"""track cleanup on a copy: zero-length, doubled-back stubs, tiny jogs (merged into a neighbour), acute corners (chamfered).
Only touches original segments (new ones get fresh UUIDs when Konnect applies them). usage: tclean.py BOARD calls.json OUT.kicad_pcb"""
import sys, math, json, collections, pcbnew
B="/home/hermann/Documents/iv3-clock/hardware/iv3-clock.kicad_pcb"
b=pcbnew.LoadBoard(sys.argv[1]); mm,FM=pcbnew.ToMM,pcbnew.FromMM
K=lambda p:(round(mm(p.x),3),round(mm(p.y),3))
calls=[]; NEW=set(); GONE=[]; stats=collections.Counter()
anch=set()
for f in b.GetFootprints():
    for p in f.Pads(): anch.add((p.GetNetname(),K(p.GetPosition())))
for v in b.GetTracks():
    if v.GetClass()=="PCB_VIA": anch.add((v.GetNetname(),K(v.GetPosition())))
def near_anchor(n,pt): return any(a[0]==n and abs(a[1][0]-pt[0])<0.02 and abs(a[1][1]-pt[1])<0.02 for a in anch)
def index():
    at=collections.defaultdict(list)
    for t in b.GetTracks():
        if t.GetClass()=="PCB_TRACK":
            at[(t.GetNetname(),t.GetLayer(),K(t.GetStart()))].append(t); at[(t.GetNetname(),t.GetLayer(),K(t.GetEnd()))].append(t)
    return at
def far(t,pt): return t.GetEnd() if K(t.GetStart())==pt else t.GetStart()
def rm(t):
    calls.append(["delete_trace",{"board":B,"uuid":t.m_Uuid.AsString()}]); b.Remove(t); GONE.append(t)
def add(n,l,w,p,q):
    if K(p)==K(q): return
    t=pcbnew.PCB_TRACK(b); t.SetStart(p); t.SetEnd(q); t.SetWidth(w); t.SetLayer(l); t.SetNet(b.GetNetsByName()[n]); b.Add(t); NEW.add(t.m_Uuid.AsString())
    calls.append(["route_trace",{"board":B,"net_name":n,"layer":b.GetLayerName(l),"width":round(mm(w),4),"x1":K(p)[0],"y1":K(p)[1],"x2":K(q)[0],"y2":K(q)[1]}])
def clear(n,l,w,segs_pts):
    """the proposed segments are clear of every other net's copper on layer l"""
    for p,q in segs_pts:
        t=pcbnew.PCB_TRACK(b); t.SetStart(p); t.SetEnd(q); t.SetWidth(w); t.SetLayer(l); KEEPALIVE.append(t)
        sh=t.GetEffectiveShape(l)
        for o in OTHERS.get(l,[]):
            if o.GetNetname()==n: continue
            c=max(0.2,mm(o.GetOwnClearance(l)),0.25 if n in ("/+30V","/BOOST_SW") else 0)
            if n in ("/+5V","/GND","/VBUS") and o.GetNetname() in ("/+30V","/BOOST_SW"): c=max(c,0.25)
            if o.GetEffectiveShape(l).Collide(sh,FM(c+0.005)): return False
    return True
KEEPALIVE=[]
orig=lambda t: t.m_Uuid.AsString() not in NEW
def unit(p,q):
    dx,dy=mm(q.x-p.x),mm(q.y-p.y); L=math.hypot(dx,dy); return (dx/L,dy/L,L)
LIVE=set(); OTHERS=collections.defaultdict(list)
def refresh():
    OTHERS.clear()
    for t in b.GetTracks():

        for l in t.GetLayerSet().CuStack(): OTHERS[l].append(t)
    for f in b.GetFootprints():
        for p in f.Pads():

            for l in p.GetLayerSet().CuStack(): OTHERS[l].append(p)
refresh()
# 1 zero length
for t in [t for t in b.GetTracks() if t.GetClass()=="PCB_TRACK" and mm(t.GetLength())<0.001]: rm(t); stats["zero"]+=1
# 2 doubled back / 3 tiny / 4 acute, repeated until nothing changes
changed=True
while changed:
    changed=False; at=index()
    for (n,l,pt),lst in list(at.items()):
        lst=[t for t in lst if t in b.GetTracks()]
        if len(lst)!=2 or near_anchor(n,pt) or not all(map(orig,lst)): continue
        a,c=lst
        if a.GetWidth()!=c.GetWidth() and min(mm(a.GetLength()),mm(c.GetLength()))>=0.1: continue
        P=pcbnew.VECTOR2I(FM(pt[0]),FM(pt[1])); A,C=far(a,pt),far(c,pt)
        ua,uc=unit(P,A),unit(P,C); cosang=ua[0]*uc[0]+ua[1]*uc[1]
        w=max(a.GetWidth(),c.GetWidth())
        if cosang>0.999:  # doubled back: shorter one lies on the longer one
            s,lg=(a,c) if ua[2]<uc[2] else (c,a); S=far(s,pt); L=far(lg,pt)
            if not clear(n,l,lg.GetWidth(),[(S,L)]): continue
            rm(s); rm(lg); add(n,l,lg.GetWidth(),S,L); stats["back"]+=1; changed=True; refresh(); break
        if min(ua[2],uc[2])<0.1:  # tiny jog: drop the vertex
            if not clear(n,l,w,[(A,C)]): stats["tiny_kept"]+=1; continue
            rm(a); rm(c); add(n,l,w,A,C); stats["tiny"]+=1; changed=True; refresh(); break
        if cosang>0.05 and min(ua[2],uc[2])>0.45:  # acute corner (< ~87 deg): chamfer it
            d=0.35; Pa=pcbnew.VECTOR2I(FM(pt[0]+ua[0]*d),FM(pt[1]+ua[1]*d)); Pc=pcbnew.VECTOR2I(FM(pt[0]+uc[0]*d),FM(pt[1]+uc[1]*d))
            wa,wc=a.GetWidth(),c.GetWidth()
            if not clear(n,l,max(wa,wc,w),[(A,Pa),(Pa,Pc),(Pc,C)]): stats["acute_kept"]+=1; continue
            rm(a); rm(c); add(n,l,wa,A,Pa); add(n,l,w,Pa,Pc); add(n,l,wc,Pc,C); stats["acute"]+=1; changed=True; refresh(); break
json.dump(calls,open(sys.argv[2],"w")); b.Save(sys.argv[3]); print(dict(stats),len(calls),"calls")
