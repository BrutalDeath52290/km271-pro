# Simulation ngspice du circuit de la carte (modeles comportementaux)
import subprocess,re
def ng(name,body):
    open(name+'.cir','w').write('* '+name+'\n'+body);r=subprocess.run(['ngspice','-b',name+'.cir'],capture_output=True,text=True)
    m={k.lower():float(v) for k,v in re.findall(r'^(\w+)\s*=\s*([-+.\deE]+)',r.stdout,re.M)}
    if not m:print(r.stdout[-1500:],r.stderr[-800:])
    return m
D='.model DS D(IS=4u N=1.15 RS=0.25 CJO=110p BV=40)\n'
P='''Vb vb 0 DC 5
Rb vb p1 {ri}
D9 p1 v5 DS
C5v v5 c1 45u
Rc c1 0 5m
* XIAO : regulateur a decoupage non modelise, on prend un regulateur lineaire (cas defavorable) 
Iload v5 0 PULSE({i0} {i1} 2m 1u 1u 5m 20m)
.ic v(v5)=4.6
'''
print('Alimentation : creux du 5 V du XIAO pendant une emission Wi-Fi')
rows=[]
for ri in(.5,1,2,3,4):
    m=ng('alim',f'.param ri={ri} i0=0.09 i1=0.40\n'+P+D+'.tran 5u 12m uic\n.control\nrun\nmeas tran repos find v(v5) at=1.9m\nmeas tran vmin min v(v5) from=2m to=7m\n.endc\n.end\n')
    rows.append((ri,m['repos'],m['vmin']));print(f"  Ri {ri} ohm : repos {m['repos']:.2f} V, creux {m['vmin']:.2f} V, marge avant 3,5 V : {m['vmin']-3.5:+.2f} V")
LV='''* tampon LV1T34 : seuil ~1.4 V, R sortie 25 ohm
.subckt LV in out vcc
Cin in 0 4p
Rin in 0 100meg
B1 x 0 V=V(vcc)*(0.5+0.5*tanh((V(in)-1.4)*8))
Ro x o1 25
Co o1 0 8p
Rz o1 out 1m
.ends
'''
print('Ligne serie 2400 bauds (bit = 417 us), cable de sortie chargee a 1 nF')
m=ng('serie',LV+'''V5 v5 0 4.6
V3 v3 0 3.3
* chaudiere -> ESP : collecteur ouvert (pire cas) + rappel R2 10k
Vg g 0 PULSE(0 5 100u 1u 1u 416u 833u)
S1 p5 0 g 0 SW
.model SW SW(VT=2.5 RON=100 ROFF=100meg)
R2 v5 p5 10k
Cp5 p5 0 1n
X4 p5 rb v3 LV
R3 rb esprx 220
Crx esprx 0 10p
* ESP -> chaudiere
Vt t 0 PULSE(0 3.3 100u 10n 10n 416u 833u)
X5 t tb v5 LV
R1 tb p6 220
Cp6 p6 0 1n
Rp6 p6 0 10k
.tran 0.2u 1.6m
.control
run
meas tran rxmax max v(esprx)
meas tran rxmin min v(esprx) from=110u to=500u
meas tran txmax max v(p6)
meas tran txmin min v(p6) from=550u to=900u
meas tran rxrise trig v(g) val=2.5 fall=1 targ v(esprx) val=1.65 rise=2
meas tran txrise trig v(t) val=1.65 rise=1 targ v(p6) val=2.5 rise=1
meas tran ip6 max i(v5)
.endc
.end
''')
print('  ',{k:float(f'{v:.3g}') for k,v in m.items()})
print('Consequence d un court-circuit de la sortie P6 vers la masse ou le 5 V : courant max = 4.6/(220+25) = %.0f mA (limite absolue de la puce : 50 mA)'%(4600/245))
print('Aucun retour de l USB vers la chaudiere (USB 5,25 V, regulation eteinte)')
m=ng('retour','Vu v5 0 5.25\nD9 p1 v5 DS\nRb p1 0 100\n'+D+'.op\n.control\nop\nlet iback_ua=v(p1)/100*1e6\nprint iback_ua\n.endc\n.end\n');print('  ',m,'microamperes')
