# v0.3 : D9 + convertisseur TPS62162 (rendement 90 %, passe en 100 % sous ~3,45 V) contre v0.2 (regulateur lineaire).
# Critere : le 3,3 V de l'ESP32 doit rester >= 3,0 V. Chaudiere = 5,0 V + resistance interne Ri (inconnue).
import subprocess,re
D='.model DS D(IS=0.2m N=1.74 RS=0.2 BV=40)\n'
def run(buck,ri,i,ms,i0=.09):
    load=f'I3 x 0 PULSE({i0} {i} 30m 1u 1u {ms}m 200m)\n'
    if buck:
        c5='C1 v5 0 40u\nC2 v5 a 400u\nRa a 0 12m\n'
        body=f'''{load}B1 v5 0 I=i(Vs)*min(1,v(o)/(0.9*max(v(v5),1)))
Bo o 0 V=min(3.3,v(v5)-0.45*i(Vs))
Vs o y 0
Ry y x 20m
C3 x 0 30u
C4 x b 200u
Rz b 0 25m
'''
    else:
        c5='C1 v5 0 45u\nC2 v5 a 400u\nRa a 0 0.25\n'
        body=f'''{load}Vs o y 0
Bo o 0 V=min(3.3,v(v5)-0.6*i(Vs))
B1 v5 0 I=i(Vs)
Ry y x 20m
C3 x 0 45u
'''
    open('/tmp/r.cir','w').write(f'* r\nVb vb 0 5\nRb vb p1 {ri}\nD9 p1 v5 DS\n{c5}{body}{D}.ic v(v5)=4.6 v(x)=3.3\n.tran 5u {32+ms}m uic\n.control\nrun\nmeas tran vm min v(x) from=28m to={31+ms}m\n.endc\n.end\n')
    r=subprocess.run(['ngspice','-b','/tmp/r.cir'],capture_output=True,text=True);m=re.search(r'vm\s*=\s*(\S+)',r.stdout)
    return float(m[1]) if m else float('nan')
R=(1,2,3,4,5)
print('Tension mini de l ESP32 (V), minimum admis 3,0. Colonnes : Ri = 1 2 3 4 5 ohms')
for i,ms,n in((.40,1,'Wi-Fi pleine puissance, 1 ms '),(.40,12,'Wi-Fi pleine puissance, 12 ms'),(.28,12,'Wi-Fi puissance reduite, 12 ms'),(.22,12,'Wi-Fi puissance mini, 12 ms  ')):
    for b,t in((0,'v0.2'),(1,'v0.3')):
        v=[run(b,r,i,ms) for r in R];print(f'{n} {t}:',*[f'{x:.2f}{" " if x>=3 else "!"}' for x in v])
