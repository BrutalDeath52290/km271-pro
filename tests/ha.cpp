#include "../src/ha.h"
int ok=0,ko=0;
#define V(x) do{bool v_=(x);v_?ok++:ko++;fprintf(stderr,"   [%s] %s\n",v_?"OK":"ECHEC",#x);}while(0)
static ha::Ordre L(const char*s,const char*d){return ha::lire(s,d,strlen(d));}
int main(){using Q=ha::Quoi;
  V(L("temp","20.5").q==Q::Temp&&L("temp","20.5").v==20.5f);V(L("temp","20.3").v==20.5f);
  for(const char*x:{"9.9","28.1","99","-5","nan","inf","20;","","abc","1e9","20 "})V(L("temp",x).q==Q::Rien);
  V(L("eau_temp","55").q==Q::EauTemp);for(const char*x:{"49","61","75"})V(L("eau_temp",x).q==Q::Rien);
  V(L("mode","off").v==km::NIGHT&&L("mode","heat").v==km::DAY&&L("mode","auto").v==km::AUTO);V(L("mode","cool").q==Q::Rien);V(L("usine","1").q==Q::Rien);
  {bool mal=false;const char*S[]={"temp","mode","eau_temp","eau_mode","x"};char b[20];for(int i=0;i<2000000;i++){size_t n=rand()%20;for(size_t k=0;k<n;k++)b[k]=rand()%3?("0123456789.-e"[rand()%13]):rand();
    auto o=ha::lire(S[rand()%5],b,n);if((o.q==Q::Temp&&!(o.v>=10&&o.v<=28))||(o.q==Q::EauTemp&&!(o.v>=50&&o.v<=60)))mal=true;}V(!mal);}
  for(int i=0;i<ha::NB;i++){auto a=ha::annonce(i,"km271_ABCDEF");printf("%s\t%s\n",a.sujet.c_str(),a.json.c_str());}
  ha::Vue v;printf("etat\t%s\n",ha::etat(v).c_str());
  v.s.haveConfig=v.s.haveWater=v.s.haveOutside=v.haveRoom=true;v.s.daySet=21;v.s.water=54;v.s.waterSet=55;v.s.outside=-7;v.s.boiler=62;v.room=19.8f;v.voulu=20;v.mv=4630;v.pile=97;v.s.burner=true;
  printf("etat\t%s\n",ha::etat(v).c_str());fprintf(stderr,"RESULTAT : %d reussies, %d echec(s)\n",ok,ko);return ko;}
