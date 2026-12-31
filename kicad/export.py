import pcbnew,json,csv,subprocess,zipfile,glob,os,collections,shutil
from pcbnew import FromMM
b=pcbnew.LoadBoard('KM271-PRO.kicad_pcb')
for t in b.GetTracks():
    if t.GetClass()=='PCB_TRACK' and t.GetNetname()=='GND' and t.GetLayer()==pcbnew.B_Cu and t.GetStart().x/1e6<98: t.SetWidth(FromMM(.25))
pcbnew.ZONE_FILLER(b).Fill(b.Zones());pcbnew.SaveBoard('KM271-PRO.kicad_pcb',b)
pcbnew.WriteDRCReport(b,'drc.txt',pcbnew.EDA_UNITS_MILLIMETRES,True)
shutil.rmtree('gerber',ignore_errors=True);os.mkdir('gerber')
L='F.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts'
r=lambda c:subprocess.run(c,shell=True,check=True,stdout=subprocess.DEVNULL)
r(f'kicad-cli pcb export gerbers -o gerber/ -l {L} --no-x2 --use-drill-file-origin --subtract-soldermask KM271-PRO.kicad_pcb')
r('kicad-cli pcb export drill -o gerber/ --format excellon --drill-origin plot --excellon-units mm --excellon-separate-th KM271-PRO.kicad_pcb')
with zipfile.ZipFile('KM271-PRO-v0.4-Gerber.zip','w',zipfile.ZIP_DEFLATED) as z:
    for f in sorted(glob.glob('gerber/*')):
        if not f.endswith('gbrjob'): z.write(f,os.path.basename(f))
meta={m[0]:m for m in json.load(open('meta.json'))}
g=collections.OrderedDict()
for ref,val,fp,l in meta.values(): g.setdefault(l,[val,fp,[]])[2].append(ref)
w=csv.writer(open('KM271-PRO-v0.4-BOM.csv','w',newline=''));w.writerow(['Designator','Value','Footprint','LCSC Part #','Qty'])
for l,(v,fp,rs) in g.items(): w.writerow([','.join(rs),v,fp,l,len(rs)])
corr={'U1':(0,0,-3.6269)}
corr.update(json.load(open('rot.json')) if os.path.exists('rot.json') else {})
w=csv.writer(open('KM271-PRO-v0.4-CPL.csv','w',newline=''));w.writerow(['Designator','Mid X','Mid Y','Layer','Rotation'])
for f in b.GetFootprints():
    if f.GetReference() in meta:
        d,dx,dy=corr.get(f.GetReference(),(0,0,0));p=f.GetPosition()
        w.writerow([f.GetReference(),f'{p.x/1e6-70+dx:.4f}mm',f'{130-p.y/1e6+dy:.4f}mm','Top',f'{(f.GetOrientationDegrees()+d)%360:g}'])
print(len(meta),'pieces',len(g),'references')
