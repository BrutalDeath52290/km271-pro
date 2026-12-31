// Chaudiere virtuelle Logamatic 2107 + ligne serie 2400 bauds + maison simplifiee.
// Elle execute exactement le km271.h embarque sur la carte.
#include "../src/km271.h"
#include <deque>
#include <vector>
#include <random>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace km; using V=std::vector<uint8_t>;
static std::mt19937 rng(271);
struct Wire{ // 4,17 ms par octet
  std::deque<std::pair<double,uint8_t>> q;double free=0;double err=0;long n=0,bad=0;
  void put(double t,uint8_t c){free=std::max(free,t)+10000./2400/1.0*1.0/1.0*1.0; // ms
    n++; if(err&&std::uniform_real_distribution<>(0,1)(rng)<err){c^=1<<(rng()%8);bad++;} q.push_back({free,c});}
  bool get(double t,uint8_t&c){if(q.empty()||q.front().first>t)return false;c=q.front().second;q.pop_front();return true;}
};
struct Boiler{ // cote chaudiere
  Wire &out,&in; bool bfu,on=true,muet=false,nakAll=false; std::deque<V> tx; enum{Idle,WaitGo,WaitBlockAck,RxB}st=Idle; double t0=0,next=100,life=0; int tries=0; V rx; int rs=0; uint8_t bcc=0;
  bool logging=false; int day=42,night=34,mode=1,ww=2,wset=55,wwt=54; double room=19.0,ext=2,flow=40; bool burner=true; uint8_t errors=0; std::vector<V> writes; int illegal=0;
  Boiler(Wire&o,Wire&i,bool b):out(o),in(i),bfu(b){}
  double target(){return (mode==0?night:day)/2.;}
  void q(uint16_t r,V d){V b{(uint8_t)(r>>8),(uint8_t)r};b.insert(b.end(),d.begin(),d.end());tx.push_back(b);}
  void cfg0(){q(0,{0x65,17,(uint8_t)night,(uint8_t)day,(uint8_t)mode,34});}
  void live(){q(0x8004,{(uint8_t)lround(target()*2)});q(0x8005,{(uint8_t)(bfu?lround(room*2):0)});q(0x8427,{(uint8_t)wwt});q(0x882b,{(uint8_t)flow});q(0x8832,{(uint8_t)(burner?1:0)});q(0x8830,{errors});q(0x893c,{(uint8_t)(int8_t)lround(ext)});q(0x8001,{2});}
  void all(){cfg0();q(0x0031,{0,0,0,0,(uint8_t)bfu,0});q(0x007e,{0,0,0,(uint8_t)wset,0,0});q(0x0085,{(uint8_t)ww,0,0,1,0,2});q(0x0010,{0x10,0x10,0x02,0x03,0x10,0x15});live();}
  void sendBlock(double t,const V&b){uint8_t x=0;for(auto c:b){out.put(t,c);x^=c;if(c==DLE){out.put(t,c);x^=c;}}out.put(t,DLE);out.put(t,ETX);out.put(t,x^DLE^ETX);}
  void accept(double t,const V&b){
    if(nakAll){out.put(t,NAK);return;}
    if(b.size()==3&&b[0]==0xEE){logging=true;tx.clear();all();out.put(t,DLE);return;}
    if(b.size()!=8){illegal++;out.put(t,NAK);return;}
    writes.push_back(b);out.put(t,DLE);
    if(b[0]==7&&b[1]==0&&!bfu){if(b[4]!=KEEP)night=b[4];if(b[5]!=KEEP)day=b[5];if(b[6]!=KEEP)mode=b[6];cfg0();live();}
    else if(b[0]==0x0C&&b[1]==0x0E){ww=b[2];}
    else if(b[0]==0x0C&&b[1]==7){wset=b[5];q(0x007e,{0,0,0,(uint8_t)wset,0,0});}
    else if(b[0]!=7)illegal++;}
  void step(double t){uint8_t c;
    if(!on||muet){while(in.get(t,c));return;}
    if(t>life+5000){life=t;if(logging)live();}
    if(st==Idle&&t>=next){ out.put(t,STX);st=WaitGo;t0=t;}
    if((st==WaitGo||st==WaitBlockAck)&&t-t0>1500){st=Idle;next=t+500;if(++tries>6){logging=false;tries=0;}}
    if(st==RxB&&t-t0>1500){st=Idle;next=t+300;out.put(t,NAK);}
    while(in.get(t,c)){
      if(st==WaitGo){ if(c==STX){out.put(t,DLE);st=RxB;rx.clear();rs=0;bcc=0;t0=t;}
        else if(c==DLE){tries=0;if(!tx.empty()){sendBlock(out.free>t?out.free:t,tx.front());st=WaitBlockAck;t0=t;}else{st=Idle;next=t+400;}}}
      else if(st==WaitBlockAck){ if(c==DLE){if(!tx.empty())tx.pop_front();st=Idle;next=t+60;tries=0;}else if(c==NAK){st=Idle;next=t+100;} }
      else if(st==RxB){bcc^=c;t0=t;
        if(rs==0){if(c==DLE)rs=1;else rx.push_back(c);}
        else if(rs==1){if(c==DLE){rx.push_back(c);rs=0;}else if(c==ETX)rs=2;else{out.put(t,NAK);st=Idle;next=t+200;}}
        else{ if(bcc)out.put(t,NAK);else accept(t,rx); st=Idle;next=t+150;}}
    }}
};
struct Sim{Wire a,b;Boiler bo;Km271 k;double t=0;
  static void tx(void*c,const uint8_t*d,size_t n){Sim*s=(Sim*)c;for(size_t i=0;i<n;i++)s->b.put(s->t,d[i]);}
  Sim(bool bfu):bo(a,b,bfu),k(tx,this){}
  void run(double ms){for(double e=t+ms;t<e;t+=2){bo.step(t);uint8_t c;while(a.get(t,c))k.byte(c,(uint32_t)t);k.tick((uint32_t)t);}}
};
static int ok=0,ko=0;
#define T(x) do{bool r_=(x);(r_?ok:ko)++;printf("   %s %s\n",r_?"[OK]":"[ECHEC]",#x);}while(0)
int main(){
  puts("1. Demarrage et lecture (sans BFU)");
  {Sim s(false);s.run(15000);auto&z=s.k.state();T(z.link);T(z.haveConfig&&z.haveRemote);T(z.daySet==21&&z.nightSet==17);T(z.mode==DAY);T(z.water==54&&z.waterSet==55);T(z.outside==2);T(z.burner);T(!z.remote);T(!z.haveRoom);T(s.bo.writes.empty());
   puts("2. Reglages depuis Maison");
   T(s.k.setDay(19.5)==Write::Queued);s.run(5000);T(s.bo.day==39);T(z.daySet==19.5f);T(s.bo.night==34&&s.bo.mode==1);
   T(s.k.setMode(AUTO)==Write::Queued);T(s.k.setWaterMode(DAY)==Write::Queued);T(s.k.setWater(52)==Write::Queued);s.run(8000);T(s.bo.mode==2&&s.bo.ww==1&&s.bo.wset==52);
   puts("3. Curseur glisse vite : un seul ordre envoye");
   size_t w=s.bo.writes.size();for(float t=16;t<=22;t+=.5f)s.k.setDay(t);s.run(5000);T(s.bo.day==44);T(s.bo.writes.size()-w<=2);
   puts("4. Valeurs dangereuses refusees");
   T(s.k.setDay(45)==Write::Range);T(s.k.setDay(NAN)==Write::Range);T(s.k.setNight(2)==Write::Range);T(s.k.setWater(75)==Write::Range);T(s.k.setWater(35)==Write::Range);
   puts("5. Temperature exterieure negative et defaut chaudiere");
   s.bo.ext=-9;s.bo.errors=1;s.run(8000);T(z.outside==-9);T(z.errors==1);
   puts("6. Chaudiere coupee puis rallumee");
   s.k.setDay(25);s.bo.on=false;s.run(130000);T(!z.link);T(!s.k.pending());T(s.k.setDay(20)==Write::NoLink);
   s.bo.on=true;s.bo.logging=false;s.bo.st=Boiler::Idle;s.bo.next=s.t;s.run(20000);T(z.link);T(s.bo.day==44);T(z.daySet==22);}
  puts("7. Commande BFU active : chauffage verrouille, lecture et eau chaude possibles");
  {Sim s(true);s.run(15000);auto&z=s.k.state();T(z.remote);T(z.haveRoom&&z.room==19);T(s.k.setDay(23)==Write::Locked);T(s.k.setMode(AUTO)==Write::Locked);T(s.k.setWater(58)==Write::Queued);s.run(4000);T(s.bo.wset==58&&s.bo.day==42);}
  puts("8. Ordre refuse par la chaudiere : 3 essais puis abandon");
  {Sim s(false);s.run(15000);s.bo.nakAll=true;s.k.setDay(20);s.run(9000);T(s.k.stats().rejected==1);T(!s.k.pending());T(s.k.state().daySet==21);}
  puts("9. Ligne perturbee : 24 h simulees, 1 octet sur 200 corrompu, un reglage par heure");
  {Sim s(false);s.a.err=s.b.err=.005;s.run(60000);int good=0;for(int h=0;h<24;h++){float t=17+h%10*.5f;for(int e=0;e<20&&s.k.setDay(t)!=Write::Queued;e++)s.run(5000);s.run(60000);for(int e=0;e<5&&s.bo.day!=(int)(t*2);e++){s.k.setDay(t);s.run(30000);}good+=s.bo.day==(int)(t*2);s.run(3000000);}
   auto&q=s.k.stats();printf("   octets %ld, corrompus %ld, blocs lus %u, blocs rejetes %u, reprises %u\n",s.a.n+s.b.n,s.a.bad+s.b.bad,q.blocks,q.badBcc,q.restarts);T(good==24);T(q.badBcc>0);T(s.bo.illegal==0);
   bool sane=true;for(auto&b:s.bo.writes)if(b[0]==7&&b[5]!=KEEP&&(b[5]<20||b[5]>56))sane=false;T(sane);}
  puts("10. Octets aleatoires (2 millions) : jamais de plantage ni d'ordre parasite");
  {long blocks=0;Km271 k([](void*c,const uint8_t*,size_t n){if(n>6)(*(long*)c)++;},&blocks);for(uint32_t i=0;i<2000000;i++){k.byte(rng()%4?rng():(uint8_t[]){STX,DLE,ETX,NAK}[rng()%4],i);if(i%50==0)k.tick(i);}T(k.stats().writes==0);}
  printf("\nRESULTAT : %d verifications reussies, %d echec(s)\n",ok,ko);
  // Journee type pour le graphique
  FILE*f=fopen("test/journee.csv","w");fprintf(f,"h,consigne,piece,exterieur,bruleur,ordre\n");
  Sim s(false);s.run(15000);double H=0,room=18.2;bool b=false;struct{double h;float t;}pl[]={{0,17},{6,20},{8.5,18},{17,21},{22.5,17}};int p=0;
  for(int m=0;m<1440;m++){H=m/60.;int o=0;if(p<5&&H>=pl[p].h){s.k.setDay(pl[p++].t);o=1;}s.run(4000);
    double ext=3-4*cos((H-15)/24*2*M_PI)*-1,set=s.bo.target();if(room<set-.25)b=true;if(room>set+.25)b=false;room+=((b?2.6:0)-(room-ext)*.062)/60;s.bo.room=room;s.bo.ext=ext;s.bo.burner=b;
    if(m%5==0||o)fprintf(f,"%.3f,%.1f,%.2f,%.1f,%d,%d\n",H,set,room,ext,b,o);}
  fclose(f);return ko?1:0;}
