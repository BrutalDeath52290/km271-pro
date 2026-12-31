// Home Assistant par MQTT : annonces automatiques, etat, ordres. Auteur : RAGOT Damien.
// C++ pur : teste sur ordinateur. HomeKit et Home Assistant passent par les memes ordres bornes.
#pragma once
#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "km271.h"

namespace ha {
struct Vue{km::State s;bool haveRoom=false;float room=0,voulu=0;int mv=0,pile=-1;};
enum class Quoi{Rien,Temp,Mode,EauTemp,EauMode};
struct Ordre{Quoi q=Quoi::Rien;float v=0;};
inline const char*mode(uint8_t m){return m==km::NIGHT?"off":m==km::DAY?"heat":"auto";}
inline std::string base(const std::string&id){return "km271/"+id;}

// sujet = fin du sujet apres ".../cmd/". Toute valeur douteuse est ignoree.
inline Ordre lire(const std::string&sujet,const char*d,size_t n){
  Ordre o;if(!d||!n||n>15)return o;
  char b[16];memcpy(b,d,n);b[n]=0;if(strlen(b)!=n)return o;
  bool t=sujet=="temp",et=sujet=="eau_temp";
  if(t||et){char*f;float v=strtof(b,&f);if(f==b||*f||!isfinite(v))return o;
    if(t?(v<10||v>28):(v<50||v>60))return o;
    o.q=t?Quoi::Temp:Quoi::EauTemp;o.v=t?roundf(v*2)/2:roundf(v);return o;}
  if(sujet=="mode"||sujet=="eau_mode"){
    int m=!strcmp(b,"off")?km::NIGHT:!strcmp(b,"heat")?km::DAY:!strcmp(b,"auto")?km::AUTO:-1;
    if(m<0)return o;
    o.q=sujet=="mode"?Quoi::Mode:Quoi::EauMode;o.v=m;}
  return o;
}
inline std::string etat(const Vue&v){
  const auto&s=v.s;std::string r="{";
  auto num=[&](const char*k,bool ok,float x){char b[64];if(ok)snprintf(b,sizeof b,"\"%s\":%.1f,",k,x);else snprintf(b,sizeof b,"\"%s\":null,",k);r+=b;};
  auto txt=[&](const char*k,const char*x){r+=std::string("\"")+k+"\":\""+x+"\",";};
  num("piece",v.haveRoom,v.room);num("consigne",v.voulu>=10,v.voulu);num("depart",s.haveConfig,s.daySet);
  num("eau",s.haveWater,s.water);num("eau_consigne",s.waterSet>0,s.waterSet);num("chaudiere",s.boiler>0,s.boiler);
  num("exterieur",s.haveOutside,s.outside);num("tension",v.mv>0,v.mv/1000.f);num("pile",v.pile>=0,v.pile);
  txt("mode",mode(s.mode));txt("eau_mode",mode(s.waterMode));
  txt("action",s.burner?"heating":"idle");txt("bruleur",s.burner?"ON":"OFF");
  txt("defaut",(s.errors||s.remoteFault)?"ON":"OFF");txt("murale",s.remote?"ON":"OFF");
  r.back()='}';return r;
}
struct Annonce{std::string sujet,json;};
constexpr int NB=11;
inline Annonce annonce(int i,const std::string&id){
  const std::string b=base(id);
  auto fin=[&](const char*cle){return std::string("\"unique_id\":\"")+id+"_"+cle+"\",\"availability_topic\":\""+b+"/lien\","
    "\"device\":{\"identifiers\":[\""+id+"\"],\"name\":\"Chaudiere Buderus\",\"manufacturer\":\"RAGOT Damien\",\"model\":\"KM271-PRO\",\"sw_version\":\"0.4.0\"}}";};
  auto clim=[&](const char*nom,const char*cle,const char*p,const char*t,const char*c,const char*m,int mn,int mx,const char*pas,bool action){
    std::string j=std::string("{\"name\":\"")+nom+"\",\"modes\":[\"auto\",\"heat\",\"off\"],\"min_temp\":"+std::to_string(mn)+",\"max_temp\":"+std::to_string(mx)+",\"temp_step\":"+pas+",\"temperature_unit\":\"C\",";
    auto st=[&](const char*k,const char*val){j+=std::string("\"")+k+"_topic\":\""+b+"/etat\",\""+k+"_template\":\"{{ value_json."+val+" }}\",";};
    st("current_temperature",t);st("temperature_state",c);st("mode_state",m);if(action)st("action","action");
    j+="\"temperature_command_topic\":\""+b+"/cmd/"+p+"temp\",\"mode_command_topic\":\""+b+"/cmd/"+p+"mode\",";
    return Annonce{"homeassistant/climate/"+id+"/"+cle+"/config",j+fin(cle)};};
  auto capteur=[&](const char*nom,const char*cle,const char*classe,const char*unite){
    return Annonce{"homeassistant/sensor/"+id+"/"+cle+"/config",std::string("{\"name\":\"")+nom+"\",\"device_class\":\""+classe+"\",\"state_class\":\"measurement\",\"unit_of_measurement\":\""+unite+"\",\"state_topic\":\""+b+"/etat\",\"value_template\":\"{{ value_json."+cle+" }}\","+fin(cle)};};
  auto binaire=[&](const char*nom,const char*cle,const char*classe){
    return Annonce{"homeassistant/binary_sensor/"+id+"/"+cle+"/config",std::string("{\"name\":\"")+nom+"\",\"device_class\":\""+classe+"\",\"state_topic\":\""+b+"/etat\",\"value_template\":\"{{ value_json."+cle+" }}\","+fin(cle)};};
  const char*C="\u00b0C";
  switch(i){
    case 0:return clim("Chauffage","chauffage","","piece","consigne","mode",10,28,"0.5",true);
    case 1:return clim("Eau chaude","eau_chaude","eau_","eau","eau_consigne","eau_mode",50,60,"1",false);
    case 2:return capteur("Piece","piece","temperature",C);
    case 3:return capteur("Eau chaude","eau","temperature",C);
    case 4:return capteur("Eau de chaudiere","chaudiere","temperature",C);
    case 5:return capteur("Exterieur","exterieur","temperature",C);
    case 6:return capteur("Alimentation carte","tension","voltage","V");
    case 7:return capteur("Pile thermometre","pile","battery","%");
    case 8:return binaire("Bruleur","bruleur","heat");
    case 9:return binaire("Defaut","defaut","problem");
    default:return binaire("Commande murale active","murale","running");
  }
}
}
