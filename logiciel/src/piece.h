// Thermometre de la piece (Bluetooth BTHome v2) et regulation. Auteur : RAGOT Damien.
// C++ pur : meme fichier sur la carte et dans les tests. Remplace la commande murale BFU (FERNBED 1 = AUS).
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>

namespace piece {
struct Mesure{bool temp=false,bouton=false;float t=0;int batterie=-1;};
// Donnees de service 0xFCD2 (https://bthome.io), non chiffrees. false = paquet inconnu ou chiffre.
inline bool lire(const uint8_t*d,size_t n,Mesure&m){
  if(!d||n<2||(d[0]&0xE0)!=0x40||(d[0]&1))return false;
  size_t i=1;m=Mesure();bool fin=false;
  auto s16=[&](size_t k){return (float)(int16_t)(d[k]|(d[k+1]<<8));};
  while(i<n&&!fin){
    uint8_t id=d[i++];size_t l=0;
    if(id>=0x0F&&id<=0x2D)l=id==0x12||id==0x13||id==0x14?2:1;   // capteurs oui/non, dont 0x1E lumiere (Shelly Display)
    else switch(id){
      case 0x00:case 0x01:case 0x09:case 0x64:case 0x2E:case 0x2F:case 0x3A:case 0x46:case 0x57:case 0x58:case 0x59:l=1;break;
      case 0x02:case 0x03:case 0x06:case 0x07:case 0x08:case 0x0C:case 0x0D:case 0x0E:case 0x3C:case 0x3D:case 0x3F:
      case 0x40:case 0x41:case 0x43:case 0x44:case 0x45:case 0x47:case 0x48:case 0x49:case 0x4A:case 0x51:case 0x52:case 0x56:case 0xF0:l=2;break;
      case 0x04:case 0x05:case 0x0A:case 0x0B:case 0x42:case 0x4B:case 0xF2:l=3;break;
      case 0x3E:case 0x4C:case 0x4D:case 0x4E:case 0x4F:case 0x50:case 0xF1:l=4;break;
      default:fin=true;break;                 // objet inconnu : on garde ce qui est deja lu
    }
    if(fin)break;
    if(i+l>n)return false;
    if(id==0x02){m.t=s16(i)*.01f;m.temp=true;}
    else if(id==0x45){m.t=s16(i)*.1f;m.temp=true;}
    else if(id==0x01)m.batterie=d[i];
    else if(id==0x3A&&d[i])m.bouton=true;
    i+=l;
  }
  if(m.temp&&!(m.t>-20&&m.t<50))m.temp=false;          // valeur absurde ignoree
  return m.temp||m.bouton;
}

// Corrige la consigne jour de la chaudiere pour que la piece atteigne la temperature demandee.
// Peu d'ordres (un toutes les 30 min au plus), correction limitee a +/-3 degres, neutre si le thermometre se tait.
class Regul{
public:
  static constexpr uint32_t PERIODE=30*60000u,PERIME=30*60000u;
  float voulu=0,ecrit=0;                               // demande dans Maison / derniere consigne envoyee
  void mesure(float t,uint32_t now){t_=vu_?t_+.3f*(t-t_):t;vu_=true;quand_=now;}
  bool valide(uint32_t now)const{return vu_&&now-quand_<PERIME;}
  float temperature()const{return t_;}
  void demande(float v,uint32_t now){voulu=v;integ_=0;force_=true;(void)now;}
  // daySet/roomTarget viennent de la chaudiere. Rend la consigne a envoyer, ou 0 s'il n'y a rien a faire.
  float calcule(uint32_t now,float daySet,float roomTarget,uint8_t mode){
    if(voulu<10||voulu>28)return 0;
    if(!force_&&passe_&&now-dernier_<PERIODE)return 0;
    float dt=passe_?fminf((now-dernier_)/3600000.f,1.f):0,c=voulu;
    if(valide(now)){
      bool jour=mode!=0&&fabsf(roomTarget-daySet)<.6f;  // jamais d'apprentissage pendant le reduit de nuit
      float e=voulu-t_;
      if(!jour&&!force_)return 0;
      if(fabsf(e)<1.f&&jour)integ_=lim(integ_+e*dt*.5f);
      c=voulu+lim(1.5f*e+integ_);
    }
    force_=false;passe_=true;dernier_=now;
    c=roundf(fminf(28,fmaxf(10,c))*2)/2;
    return fabsf(c-daySet)>=.45f?c:0;
  }
private:
  static float lim(float x){return fmaxf(-3,fminf(3,x));}
  float t_=0,integ_=0;uint32_t quand_=0,dernier_=0;bool vu_=false,passe_=false,force_=false;
};
}
