// Tests du thermometre et de la regulation : maison simplifiee sur 14 jours.
#include "../src/piece.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
using namespace piece;static int ok=0,ko=0;
#define V(x) do{bool v_=(x);v_?ok++:ko++;printf("   [%s] %s\n",v_?"OK":"ECHEC",#x);}while(0)
int main(){
  Mesure m;
  puts("1. Paquets BTHome");
  {uint8_t a[]={0x44,0x00,0x07,0x01,0x64,0x2E,0x37,0x45,0xCD,0x00};V(lire(a,sizeof a,m)&&m.temp&&fabsf(m.t-20.5f)<.01f&&m.batterie==100&&!m.bouton);}
  // Shelly BLU H&T Display ZB : 0x1E (lumiere, 0 a 2) arrive avant la temperature, 0x64 (niveau de lumiere) apres
  {uint8_t a[]={0x40,0x00,0x29,0x01,0x64,0x15,0x00,0x1E,0x02,0x2E,0x1C,0x45,0xFC,0x00,0x64,0x02};V(lire(a,sizeof a,m)&&m.temp&&fabsf(m.t-25.2f)<.01f&&m.batterie==100&&!m.bouton);}
  {uint8_t a[]={0x40,0x00,0x2A,0x01,0x64,0x15,0x00,0x3A,0x01};V(lire(a,sizeof a,m)&&m.bouton&&!m.temp);}
  {uint8_t a[]={0x40,0x00,0x29,0x1E,0x02,0x2E,0x1C,0x45,0xFC};V(!lire(a,sizeof a,m));}
  {uint8_t a[]={0x44,0x01,0x64,0x2E,0x37,0x3A,0x01,0x45,0xE7,0xFF};V(lire(a,sizeof a,m)&&m.bouton&&fabsf(m.t+2.5f)<.01f);}
  {uint8_t a[]={0x41,0x45,0xCD,0x00};V(!lire(a,sizeof a,m));}
  {uint8_t a[]={0x44,0x45,0xCD};V(!lire(a,sizeof a,m));}
  {uint8_t a[]={0x44,0x45,0xFF,0x7F};V(!lire(a,sizeof a,m));}
  {bool fou=false;uint8_t b[31];for(int i=0;i<1000000;i++){size_t n=rand()%32;for(size_t k=0;k<n;k++)b[k]=rand();if(lire(b,n,m)&&m.temp&&(m.t<-20||m.t>50))fou=true;}V(!fou);}
  puts("2. Regulation, loi d'eau mal reglee (-2 a +2 degres), 14 jours, nuit a 17");
  for(float biais:{-2.f,-1.f,0.f,1.f,2.f})for(int avec:{0,1}){
    Regul r;r.voulu=20;float day=20,piece_=18.5;int ordres=0;float maxe=0,som=0;int n=0,hmax=0,hj=0;
    for(uint32_t mn=0;mn<14*1440;mn++){uint32_t now=mn*60000u+1000;int h=(mn/60)%24;if(mn%1440==0)hj=0;
      bool jour=h>=6&&h<22;float cible=jour?day:17;
      piece_+=(cible+biais+(h>12&&h<17?.6f:0)-piece_)/(10*60);   // apports du soleil l'apres-midi, inertie 10 h
      if(avec){if(mn%3==0)r.mesure(piece_+(rand()%3-1)*.1f,now);float c=r.calcule(now,day,cible,2);if(c){day=c;ordres++;hj++;hmax=std::max(hmax,hj);if(c<17||c>23.01)ko++;}}
      if(mn>4*1440&&h>=16&&h<22){float e=fabsf(piece_-20);maxe=std::max(maxe,e);som+=e;n++;}
    }
    printf("   biais %+.0f %s : ecart moyen %.2f, maxi %.2f degre, %d ordres (%d/jour maxi)\n",biais,avec?"avec thermometre":"sans            ",som/n,maxe,ordres,hmax);
    if(avec){V(som/n<.6f);V(hmax<=20);}
  }
  puts("3. Thermometre en panne : retour a la consigne demandee");
  {Regul r;r.voulu=20;r.mesure(17,0);float c=r.calcule(1000,20,20,2);V(c==23);V(r.calcule(60000,23,23,2)==0);V(r.calcule(1000+31*60000u,23,23,2)==20);}
  puts("4. Jamais hors de 10-28");
  {Regul r;r.voulu=28;r.mesure(15,0);float c=r.calcule(1,20,20,1);V(c==28);r.demande(10,2);r.mesure(30,2);V(r.calcule(3,28,28,1)==10);}
  puts("5. Compteur de temps qui repasse a zero (49 jours)");
  {Regul r;r.voulu=20;uint32_t t=0xFFFFF000u;r.mesure(18,t);V(r.calcule(t,20,20,1)>20);r.mesure(18,t+10000);V(r.valide(t+20000));V(r.calcule(t+20000,23,23,1)==0);}
  printf("\nRESULTAT : %d reussies, %d echec(s)\n",ok,ko);return ko;}
