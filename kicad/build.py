import pcbnew,json
from pcbnew import VECTOR2I,FromMM,ToMM
K='/usr/share/kicad/footprints/'
b=pcbnew.BOARD()
mm=lambda x,y:VECTOR2I(FromMM(x),FromMM(y))
ds=b.GetDesignSettings()
ds.SetAuxOrigin(mm(70,130)); ds.m_TrackMinWidth=FromMM(.15); ds.m_MinClearance=FromMM(.15); ds.m_ViasMinSize=FromMM(.5); ds.m_MinThroughDrill=FromMM(.2)
ds.m_CopperEdgeClearance=FromMM(.15); ds.m_HoleToHoleMin=FromMM(.25); ds.m_HoleClearance=FromMM(.2); ds.m_SolderMaskMinWidth=0
nc=ds.m_NetSettings.m_DefaultNetClass
nc.SetClearance(FromMM(.18));nc.SetTrackWidth(FromMM(.25));nc.SetViaDiameter(FromMM(.6));nc.SetViaDrill(FromMM(.3))
nets={}
def net(n):
    if n not in nets:
        x=pcbnew.NETINFO_ITEM(b,n);b.Add(x);nets[n]=x
    return nets[n]
RF=('Resistor_SMD.pretty','R_0603_1608Metric');CF=('Capacitor_SMD.pretty','C_0603_1608Metric');C8=('Capacitor_SMD.pretty','C_0805_2012Metric')
CT=('/tmp/lib/x.pretty','CP_Elec_6.3x5.4_Yunxing_SPT')
LL=('/tmp/lib/x.pretty','L_Changjiang_FTC252012S')
LV=('LED_SMD.pretty','LED_0603_1608Metric');SO=('Package_TO_SOT_SMD.pretty','SOT-23-5');DS=('Diode_SMD.pretty','D_SOD-323_HandSoldering')
SW=('Button_Switch_SMD.pretty','SW_Push_1P1T_XKB_TS-1187A')
P=[ # ref,val,fp,lcsc,x,y,rot,pads
('U1','ESP32-S3-WROOM-1-N8R2',('RF_Module.pretty','ESP32-S3-WROOM-1'),'C2913204',156.58,96.88,0,{1:'GND',2:'+3V3',3:'EN',4:'V5M',10:'U1TX',11:'U1RX',13:'USB_DM_S',14:'USB_DP_S',23:'LED1',27:'IO0',31:'LED2',40:'GND',41:'GND'}),
('J1','KM271-CON',('/tmp/km/repo/KM217-WiFi/lib/KM217-WiFi.pretty','LM2107_ComModuleCon'),'',99.4,123.698,0,{1:'LM_P1',2:'GND',3:'LM_P3',4:'LM_P4',5:'LM_P5',6:'LM_P6',7:'LM_P7',8:'LM_P8'}),
('J2','USB-C',('Connector_USB.pretty','USB_C_Receptacle_HRO_TYPE-C-31-M-12'),'C165948',126,93.55,180,{'A1':'GND','A12':'GND','B1':'GND','B12':'GND','A4':'VBUS','A9':'VBUS','B4':'VBUS','B9':'VBUS','A5':'CC1','B5':'CC2','A6':'USB_DP','B6':'USB_DP','A7':'USB_DM','B7':'USB_DM','S1':'GND'}),
('R40','5K1',RF,'C23186',120.8,100.6,90,{1:'CC1',2:'GND'}),
('R41','5K1',RF,'C23186',131.2,100.6,90,{1:'CC2',2:'GND'}),
('D9','1N5819WS',DS,'C191023',93.05,108.6,270,{1:'+5V',2:'LM_P1'}),
('D8','1N5819WS',DS,'C191023',116.6,97,90,{1:'+5V',2:'VBUS'}),
('D10','SMAJ5.0A',('Diode_SMD.pretty','D_SMA'),'C19077523',87.4,107.4,90,{1:'LM_P1',2:'GND'}),
('U3','SRV05-4',('Package_TO_SOT_SMD.pretty','SOT-23-6'),'C7420376',126,103.4,90,{1:'USB_DM',2:'GND',3:'USB_DP',4:'CC2',5:'VBUS',6:'CC1'}),
('U4','SN74LV1T34DBV',SO,'C100024',107.5,106,0,{2:'LM_P5',3:'GND',4:'RX_B',5:'+3V3'}),
('U5','SN74LV1T34DBV',SO,'C100024',114.5,106,180,{2:'U1TX',3:'GND',4:'TX_B',5:'+5V'}),
('R1','220',RF,'C22962',110.7,109.6,180,{1:'TX_B',2:'LM_P6'}),
('R2','10K',RF,'C25804',103.2,106,90,{1:'+5V',2:'LM_P5'}),
('R3','220',RF,'C22962',110.8,102.2,0,{1:'RX_B',2:'U1RX'}),
('C9','100n',CF,'C14663',107.5,102.6,180,{1:'+3V3',2:'GND'}),
('C10','100n',CF,'C14663',114.6,109.6,0,{1:'+5V',2:'GND'}),
('R11','100K',RF,'C25803',98.4,99.4,90,{1:'LM_P7',2:'EXH_K'}),
('C12','33n',CF,'C21117',100.8,99.4,90,{1:'LM_P7',2:'LM_P4'}),
('R17','3K3',RF,'C22978',96,99.4,90,{1:'LM_P3',2:'EXH_K'}),
('C11','100n',CF,'C14663',93.6,99.4,90,{1:'LM_P3',2:'LM_P4'}),
('R32','10K',RF,'C25804',103.2,99.4,90,{1:'LM_P8',2:'LM_P4'}),
('C1','22u',C8,'C45783',119.3,112.3,90,{1:'+5V',2:'GND'}),
('C2','22u',C8,'C45783',122.3,112.3,90,{1:'+5V',2:'GND'}),
('C3','22u',C8,'C45783',125.3,112.3,90,{1:'+5V',2:'GND'}),
('U8','TPS62162',('Package_SON.pretty','WSON-8-1EP_2x2mm_P0.5mm_EP0.9x1.6mm'),'C40256',135,110,0,{1:'GND',2:'+5V',3:'+5V',4:'GND',5:'GND',6:'+3V3',7:'SW',9:'GND'}),
('L1','2u2',LL,'C5832372',139,109.6,0,{1:'SW',2:'+3V3'}),
('C4','22u',C8,'C45783',132.2,110,90,{1:'+5V',2:'GND'}),
('C5','22u',C8,'C45783',142,110,90,{1:'+3V3',2:'GND'}),
('C6','22u',C8,'C45783',144.2,110,90,{1:'+3V3',2:'GND'}),
('C20','220u',CT,'C41410193',116.6,119.4,270,{1:'+5V',2:'GND'}),
('C21','220u',CT,'C41410193',131.7,119.4,270,{1:'+5V',2:'GND'}),
('C22','220u',CT,'C41410193',139.1,119.4,270,{1:'+3V3',2:'GND'}),
('R5','100K',RF,'C25803',143.6,101.6,90,{1:'V5M',2:'+5V'}),
('R12','100K',RF,'C25803',146,101.6,90,{1:'V5M',2:'GND'}),
('C23','100n',CF,'C14663',141.2,101.6,90,{1:'V5M',2:'GND'}),
('C7','22u',C8,'C45783',143.6,94.3,90,{1:'+3V3',2:'GND'}),
('C8','100n',CF,'C14663',146,94.2,90,{1:'+3V3',2:'GND'}),
('R29','10K',RF,'C25804',146,97.7,90,{1:'EN',2:'+3V3'}),
('C30','1u',CF,'C15849',143.6,97.7,270,{1:'EN',2:'GND'}),
('R69','22',RF,'C23345',136.5,104.4,0,{1:'USB_DP',2:'USB_DP_S'}),
('R70','22',RF,'C23345',136.5,102.6,0,{1:'USB_DM',2:'USB_DM_S'}),
('SW3','BOOT',SW,'C318884',163.322,122.174,270,{1:'GND',2:'IO0'}),
('SW4','RESET',SW,'C318884',153.2,122.174,270,{1:'GND',2:'EN'}),
('R27','10K',RF,'C25804',168.6,110.5,90,{1:'IO0',2:'+3V3'}),
('D1','LED WiFi',LV,'C2286',146.5,117,90,{1:'LED1_K',2:'+3V3'}),
('D2','LED Vie',LV,'C2286',143.8,117,90,{1:'LED2_K',2:'+3V3'}),
('R23','220',RF,'C22962',146.5,121,90,{1:'LED1',2:'LED1_K'}),
('R24','220',RF,'C22962',143.8,121,90,{1:'LED2',2:'LED2_K'}),
]
meta=[]
for ref,val,(lib,n),lcsc,x,y,rot,pads in P:
    f=pcbnew.FootprintLoad(lib if lib[0]=='/' else K+lib,n); assert f,(lib,n)
    f.SetReference(ref);f.SetValue(val);b.Add(f);f.SetPosition(mm(x,y));f.SetOrientationDegrees(rot)
    f.Value().SetVisible(False)
    used=set()
    for p in f.Pads():
        k=p.GetNumber()
        kk=int(k) if k.isdigit() and int(k) in pads else k
        if kk in pads: p.SetNet(net(pads[kk]));used.add(kk)
    if used!=set(pads): print('PADS?',ref,set(pads)-used,[p.GetNumber() for p in f.Pads()][:9])
    if lcsc: meta.append((ref,val,n,lcsc))
json.dump(meta,open('meta.json','w'))
def poly(pts,layer=pcbnew.Edge_Cuts):
    for i in range(len(pts)):
        s=pcbnew.PCB_SHAPE(b);s.SetShape(pcbnew.SHAPE_T_SEGMENT);s.SetLayer(layer);s.SetWidth(FromMM(.1))
        s.SetStart(mm(*pts[i]));s.SetEnd(mm(*pts[(i+1)%len(pts)]));b.Add(s)
A=lambda l:[(70+x,130-y) for x,y in l]
poly(A([(100.815,0),(41.75,0),(41.75,15),(38.25,15),(38.25,5.75),(20.5,5.75),(20.5,15),(17,15),(17,0),(0,0),(0,40),(100.815,40)]))
poly(A([(52,10.25),(58,10.25),(58,4.25),(52,4.25)]))
h=pcbnew.FootprintLoad(K+'MountingHole.pretty','MountingHole_3.2mm_M3');h.SetReference('H1');b.Add(h);h.SetPosition(mm(76.2,126));h.Reference().SetVisible(False);h.Value().SetVisible(False)
def txt(t,x,y,s=1,l=pcbnew.F_SilkS):
    q=pcbnew.PCB_TEXT(b);q.SetText(t);q.SetPosition(mm(x,y));q.SetTextSize(mm(s,s));q.SetTextThickness(FromMM(.15*s));q.SetLayer(l)
    if l==pcbnew.B_SilkS:q.SetMirrored(True)
    b.Add(q)
txt('KM271-PRO v0.4 PROTOTYPE',88,92.6,1);txt('RAGOT Damien - 2026',85,94.8,1);txt('USB-C',126,99.2,.8)
txt('Derived from KM271-WiFi v2.1.4 by Daniel Glaser (the78mole)',141,127.2,.9,pcbnew.B_SilkS)
txt('TAPR OHL 1.0 - KL4 slot only - test on USB first',141,128.8,.9,pcbnew.B_SilkS)
txt('TOP',74,110,1.5)
def zone(layer,pts,netn='GND',keep=False):
    z=pcbnew.ZONE(b);z.SetLayer(layer) if not keep else z.SetLayerSet(pcbnew.LSET.AllCuMask())
    o=z.Outline();o.NewOutline()
    for x,y in pts:o.Append(FromMM(x),FromMM(y))
    if keep:
        z.SetIsRuleArea(True);z.SetDoNotAllowCopperPour(True);z.SetDoNotAllowTracks(True);z.SetDoNotAllowVias(True);z.SetDoNotAllowPads(False);z.SetDoNotAllowFootprints(False)
    else:
        z.SetNet(net(netn));z.SetLocalClearance(FromMM(.25));z.SetMinThickness(FromMM(.25));z.SetThermalReliefGap(FromMM(.25));z.SetThermalReliefSpokeWidth(FromMM(.4));z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    b.Add(z)
full=[(70.4,90.4),(170.4,90.4),(170.4,129.6),(112.2,129.6),(112.2,112.9),(70.4,112.9)]
if __name__=='__main__':
    # pas de cuivre sous l'antenne ni dans les contacts
    zone(None,[(146.5,89),(166.8,89),(166.8,90.9),(146.5,90.9)],keep=True)
    for x in (90.2,91.78,94.32,96.86,99.4,101.94,104.48,107.02,108.7):
        zone(None,[(x-.2,113.3),(x+.2,113.3),(x+.2,124.2),(x-.2,124.2)],keep=True)
    for f in b.GetFootprints():
        r=f.Reference();r.SetTextSize(mm(.7,.7));r.SetTextThickness(FromMM(.12))
    for n,w,pts in[('+5V',.25,[(134.05,109.75),(134.05,110.25),(133,110.25),(132.7,110.6),(132.2,110.95)]),('GND',.25,[(134.05,109.25),(134.7,109.3)]),('GND',.25,[(134.05,109.25),(133.4,109.25),(132.2,109.05)]),
        ('GND',.25,[(134.05,110.75),(134.7,110.7)]),('GND',.25,[(135.95,110.75),(135.3,110.7)]),('SW',.25,[(135.95,109.75),(138.175,109.75)]),
        ('+3V3',.25,[(135.95,110.25),(136.8,110.25),(136.8,111.7),(139.825,111.7),(139.825,110.4)]),('+3V3',.45,[(139.825,110.4),(140.6,110.95),(142,110.95),(144.2,110.95)])]:
        for a,c in zip(pts,pts[1:]):
            t=pcbnew.PCB_TRACK(b);t.SetStart(mm(*a));t.SetEnd(mm(*c));t.SetWidth(FromMM(w));t.SetNet(net(n));b.Add(t)
    pcbnew.SaveBoard('stage1.kicad_pcb',b)
    pcbnew.ExportSpecctraDSN(b,'mini.dsn')
    for f in b.GetFootprints():
        if f.GetReference() in('J1','J2','U1','SW3'):
            print(f.GetReference(),[(p.GetNumber(),round(ToMM(p.GetPosition().x),2),round(ToMM(p.GetPosition().y),2)) for p in f.Pads()][:9])
