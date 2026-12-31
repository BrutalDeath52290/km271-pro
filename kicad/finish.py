import re,subprocess,pcbnew,math,sys
from pcbnew import FromMM,ToMM
exec(open('build.py').read().replace("__name__=='__main__'","False"))
b2=pcbnew.LoadBoard('stage1.kicad_pcb')
s=open('mini.dsn').read()
m=re.search(r'\(class kicad_default(.*?)\(circuit',s,re.S)
PW=['+5V','+3V3','LM_P1','VBUS']
body=m[1]
toks=[t for t in re.findall(r'"[^"]*"|\S+',body)]
keep=[t for t in toks if t.strip('"') not in PW]
q=lambda n:next(t for t in toks if t.strip('"')==n)
rest=s[m.end()-8:]
via=re.search(r'\(use_via ([^)]*)\)',rest)[1]
new='(class kicad_default '+' '.join(keep)+'\n (circuit'
s=s[:m.start()]+f'(class power {" ".join(q(n) for n in PW)} (circuit (use_via {via})) (rule (width 450) (clearance 180.1)))\n'+new+s[m.end():]
open('mini2.dsn','w').write(s)
s=s.replace('(type route)','(type protect)');open('mini2.dsn','w').write(s)
import os
for _ in range(6):
    subprocess.run('java -jar /tmp/fr-2.0.1.jar --gui.enabled=false -de mini2.dsn -do mini2.ses -mp 80 -mt 1 >/tmp/fr3.log 2>&1',shell=True,timeout=280)
    if os.path.getsize('mini2.ses')>1000:break
print(open('/tmp/fr3.log').read()[-500:])
sys.path.insert(0,'/tmp')
import sx
S=sx.parse(open('mini2.ses').read());R=sx.g(S,'routes')[0];res=sx.g(R,'resolution')[0];U=1000/float(res[2])
P2=lambda x,y:pcbnew.VECTOR2I(round(float(x)*U),round(-float(y)*U))
for nn in sx.g(sx.g(R,'network_out')[0],'net'):
    N=b2.FindNet(nn[1]);assert N,nn[1]
    for w in sx.g(nn,'wire'):
        p=sx.g(w,'path')[0];L=b2.GetLayerID(p[1]);W=round(float(p[2])*U);c=p[3:]
        for i in range(0,len(c)-2,2):
            t=pcbnew.PCB_TRACK(b2);t.SetStart(P2(c[i],c[i+1]));t.SetEnd(P2(c[i+2],c[i+3]));t.SetWidth(W);t.SetLayer(L);t.SetNet(N);b2.Add(t)
    for v in sx.g(nn,'via'):
        t=pcbnew.PCB_VIA(b2);t.SetPosition(P2(v[2],v[3]));t.SetWidth(FromMM(.6));t.SetDrill(FromMM(.3));t.SetNet(N);b2.Add(t)
b=b2; nets={n:b.FindNet(n) for n in ['GND']}
for l in(pcbnew.F_Cu,pcbnew.B_Cu): zone(l,full)
# vias de couture GND
obst=[(t.GetStart(),t.GetEnd(),t.GetWidth()/2,t) for t in b.GetTracks()]
pads=[p for f in b.GetFootprints() for p in f.Pads()]
from pcbnew import VECTOR2I
textes=[(r.GetLeft()/1e6-.6,r.GetTop()/1e6-.6,r.GetRight()/1e6+.6,r.GetBottom()/1e6+.6) for r in (d.GetBoundingBox() for d in b.GetDrawings() if 'TEXT' in d.GetClass())]
def ok(x,y):
    if any(x0<x<x1 and y0<y<y1 for x0,y0,x1,y1 in textes):return False   # aucun trou sous les lettres
    p=VECTOR2I(FromMM(x),FromMM(y));r=FromMM(.3+.22)
    if 145.5<x<167.8 and y<91.8:return False
    if x<112.6 and y>112.0:return False
    if x<71 or x>170 or y<91 or y>129:return False
    if 120.8<x<129.2 and 118.6<y<127:return False
    if math.hypot(x-76.2,y-126)<4:return False
    for s,e,w,t in obst:
        if False and t.Type()!=pcbnew.PCB_VIA_T: continue
        if pcbnew.SEG(s,e).Distance(p)<w+r+(FromMM(.3) if t.Type()==pcbnew.PCB_VIA_T else 0):return False
    for q in pads:
        bb=q.GetBoundingBox();bb.Inflate(r+FromMM(.05))
        if bb.Contains(p):return False
    return True
n=0
for i in range(0,34):
    for j in range(0,14):
        x,y=71.5+i*3,91.5+j*2.9
        if ok(x,y):
            v=pcbnew.PCB_VIA(b);v.SetPosition(VECTOR2I(FromMM(x),FromMM(y)));v.SetWidth(FromMM(.6));v.SetDrill(FromMM(.3));v.SetNet(nets['GND']);b.Add(v);n+=1
print('vias',n)
b.BuildConnectivity();pcbnew.ZONE_FILLER(b).Fill(b.Zones())
pcbnew.SaveBoard('KM271-PRO.kicad_pcb',b)
b=pcbnew.LoadBoard('KM271-PRO.kicad_pcb')
pcbnew.WriteDRCReport(b,'drc.txt',pcbnew.EDA_UNITS_MILLIMETRES,True)
