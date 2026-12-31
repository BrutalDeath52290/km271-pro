// Dialogue 3964R avec une Buderus Logamatic 2107 (emplacement KM271, 2400 bauds 8N1).
// Auteur : RAGOT Damien. Code C++ pur : le meme fichier tourne sur l'ESP32 et dans le simulateur.
// Registres et sequence d'apres ESP_Buderus_KM271 (Sven T. / dewenni, Michael Meyer, licence MIT).
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>

namespace km {
constexpr uint8_t STX=0x02, ETX=0x03, DLE=0x10, NAK=0x15, KEEP=0x65;
constexpr uint32_t ACK_TIMEOUT=2000, LINK_TIMEOUT=120000, CHAR_TIMEOUT=500;
enum Mode : uint8_t { NIGHT=0, DAY=1, AUTO=2 };

struct State {
  bool link=false;                       // liaison etablie
  bool haveConfig=false, haveRoom=false, haveWater=false, haveOutside=false, haveRemote=false;
  float daySet=0, nightSet=0, roomTarget=0, room=0;
  uint8_t mode=DAY, waterMode=AUTO, waterSet=0, water=0, boiler=0;
  int8_t outside=0;
  bool remote=false;                     // commande murale BFU active : reglages verrouilles
  bool burner=false, remoteFault=false;
  uint8_t errors=0;                      // defauts chaudiere (0x8830)
};
struct Stats { uint32_t blocks=0, badBcc=0, writes=0, rejected=0, restarts=0, refused=0; };
enum class Write { Queued, Locked, NoLink, Range, Busy };

class Km271 {
public:
  using TxFn=void(*)(void*,const uint8_t*,size_t);
  Km271(TxFn f,void*c):tx_(f),ctx_(c){}
  const State& state() const {return s_;}
  const Stats& stats() const {return st_;}
  bool pending() const {return n_>0;}

  // --- Seules ecritures possibles : consignes et modes, bornes strictes. Aucun reglage installateur.
  Write setDay(float t)  {return temp(3,t);}
  Write setNight(float t){return temp(2,t);}
  Write setMode(Mode m){
    if(m>AUTO)return Write::Range;
    if(auto e=guard(true);e!=Write::Queued)return e;
    uint8_t b[8]={7,0,KEEP,KEEP,KEEP,KEEP,(uint8_t)m,KEEP};return push(b);}
  Write setWaterMode(Mode m){
    if(m>AUTO)return Write::Range;
    if(auto e=guard(false);e!=Write::Queued)return e;
    uint8_t b[8]={0x0C,0x0E,(uint8_t)m,KEEP,KEEP,KEEP,KEEP,KEEP};return push(b);}
  Write setWater(float t){
    if(!(t>=50&&t<=60))return Write::Range;       // 50 mini (legionelles), 60 maxi (brulures)
    if(auto e=guard(false);e!=Write::Queued)return e;
    uint8_t b[8]={0x0C,0x07,KEEP,KEEP,KEEP,(uint8_t)lroundf(t),KEEP,KEEP};return push(b);}

  void tick(uint32_t now){
    now_=now;
    if(!seen_){seen_=true;lastRx_=lastByte_=now;}
    if(now-lastRx_>LINK_TIMEOUT){restart();lastRx_=now;}
    else if((h_==Ready||h_==Cmd||h_==WReady||h_==WAck)&&now-shake_>=ACK_TIMEOUT)restart();
    if((rx_==On||rx_==Dle||rx_==Bcc)&&now-lastByte_>CHAR_TIMEOUT)rx_=Sync;   // bloc interrompu
  }
  void byte(uint8_t c,uint32_t now){
    now_=now;lastRx_=lastByte_=now;seen_=true;bcc_^=c;
    switch(rx_){
      case Sync: if(c==STX){rx_=Idle;control(STX);} break;
      case Idle:
        len_=0;bcc_=c;
        if(c==STX||c==DLE||c==NAK)control(c);
        else{buf_[len_++]=c;rx_=On;} break;
      case On: if(c==DLE)rx_=Dle; else store(c); break;
      case Dle:
        if(c==DLE){rx_=On;store(c);} else {rx_=c==ETX?Bcc:Sync;}
        break;
      case Bcc:
        rx_=Idle;
        if(bcc_){st_.badBcc++;ctl(NAK);}
        else{st_.blocks++;block();} break;
    }
  }
private:
  enum Rx{Sync,Idle,On,Dle,Bcc}; enum Hs{Start,Ready,Cmd,Log,WReady,WAck};
  static constexpr int Q=6;
  TxFn tx_;void*ctx_;State s_;Stats st_;
  Rx rx_=Sync;Hs h_=Start;uint8_t buf_[20]{},bcc_=0;int len_=0;
  uint32_t now_=0,lastRx_=0,lastByte_=0,shake_=0;bool seen_=false;
  uint8_t q_[Q][8]{};int n_=0,retry_=0;

  void store(uint8_t c){if(len_>=20){rx_=Sync;return;}buf_[len_++]=c;}
  void ctl(uint8_t c){tx_(ctx_,&c,1);}
  void send(const uint8_t*d,int n){
    uint8_t o[40],b=0;int k=0;
    for(int i=0;i<n;i++){o[k++]=d[i];b^=d[i];if(d[i]==DLE){o[k++]=DLE;b^=DLE;}}
    o[k++]=DLE;o[k++]=ETX;b^=DLE^ETX;o[k++]=b;tx_(ctx_,o,k);
  }
  void go(Hs h){h_=h;shake_=now_;}
  void restart(){                          // on ne rejoue jamais un vieil ordre apres une coupure
    if(h_!=Start)st_.restarts++;
    h_=Start;rx_=Sync;n_=0;retry_=0;State z;z.daySet=s_.daySet;z.nightSet=s_.nightSet;s_=z;
  }
  Write guard(bool heating){
    if(h_<Log)return Write::NoLink;
    if(heating&&(!s_.haveRemote||s_.remote)){st_.refused++;return Write::Locked;}
    return Write::Queued;}
  Write temp(int off,float t){
    if(!(t>=10&&t<=28))return Write::Range;       // rejette aussi NaN
    if(auto e=guard(true);e!=Write::Queued)return e;
    uint8_t b[8]={7,0,KEEP,KEEP,KEEP,KEEP,KEEP,KEEP};b[2+off]=(uint8_t)lroundf(t*2);return push(b);}
  Write push(const uint8_t b[8]){
    // un nouvel ordre remplace l'ancien du meme type (curseur que l'on fait glisser) ; jamais celui en cours d'envoi
    for(int i=(h_==WReady||h_==WAck)?1:0;i<n_;i++){
      bool same=true;for(int j=0;j<8;j++)if(j<2?q_[i][j]!=b[j]:(q_[i][j]==KEEP)!=(b[j]==KEEP))same=false;
      if(same){memcpy(q_[i],b,8);return Write::Queued;}}
    if(n_>=Q)return Write::Busy;
    memcpy(q_[n_++],b,8);return Write::Queued;}
  void pop(){for(int i=1;i<n_;i++)memcpy(q_[i-1],q_[i],8);if(n_)n_--;retry_=0;}
  void apply(const uint8_t*b){             // ordre accepte par la chaudiere
    if(b[0]==7){if(b[4]!=KEEP)s_.nightSet=b[4]/2.f;if(b[5]!=KEEP)s_.daySet=b[5]/2.f;if(b[6]!=KEEP)s_.mode=b[6];}
    else if(b[1]==0x0E)s_.waterMode=b[2]; else s_.waterSet=b[5];}
  void rejected(){if(++retry_>2){st_.rejected++;pop();}h_=Log;}
  void control(uint8_t c){
    switch(h_){
      case Start: if(c==STX){ctl(STX);go(Ready);} break;
      case Ready: if(c==DLE){const uint8_t l[3]={0xEE,0,0};send(l,3);go(Cmd);}else restart(); break;
      case Cmd:   if(c==DLE){h_=Log;s_.link=true;}else restart(); break;
      case Log:   if(c==STX){if(n_){ctl(STX);go(WReady);}else ctl(DLE);} break;
      case WReady:if(c==DLE){send(q_[0],8);go(WAck);}else if(c==NAK)rejected();else restart(); break;
      case WAck:  if(c==DLE){apply(q_[0]);st_.writes++;pop();h_=Log;}else if(c==NAK)rejected();else restart(); break;
    }
  }
  void block(){
    if(h_!=Log){restart();return;}
    if(len_>=3)parse();
    ctl(DLE);
  }
  void parse(){
    const uint16_t r=buf_[0]<<8|buf_[1];const uint8_t*d=buf_+2;const int n=len_-2;
    switch(r){
      case 0x0000: if(n>=5){s_.nightSet=d[2]/2.f;s_.daySet=d[3]/2.f;if(d[4]<=2)s_.mode=d[4];s_.haveConfig=true;} break;
      case 0x0031: if(n>=5){s_.remote=d[4]!=0;s_.haveRemote=true;} break;
      case 0x007e: if(n>=4)s_.waterSet=d[3]; break;
      case 0x0085: if(n>=1&&d[0]<=2)s_.waterMode=d[0]; break;
      case 0x8001: s_.remoteFault=d[0]&0x0C; break;
      case 0x8004: s_.roomTarget=d[0]/2.f; break;
      case 0x8005: s_.haveRoom=d[0]>=10&&d[0]<=80; if(s_.haveRoom)s_.room=d[0]/2.f; break;
      case 0x8427: s_.water=d[0];s_.haveWater=true; break;
      case 0x882b: s_.boiler=d[0]; break;
      case 0x8830: s_.errors=d[0]; break;
      case 0x8832: s_.burner=d[0]!=0; break;
      case 0x893c: s_.outside=(int8_t)d[0];s_.haveOutside=true; break;
    }
  }
};
}
