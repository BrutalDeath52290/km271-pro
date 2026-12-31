// Chaudiere Buderus Logamatic 2107 -> Apple Home et Home Assistant (MQTT), sans Raspberry Pi ni cloud.
// Carte KM271-PRO v0.3, logiciel 0.4. Auteur : RAGOT Damien.
#include <Arduino.h>
#include "HomeSpan.h"
#include "km271.h"
#include "piece.h"
#include "ha.h"
#include <WebServer.h>
#include <mqtt_client.h>
#include <BLE.h>
#include <Preferences.h>

constexpr int PIN_RX=18, PIN_TX=17, PIN_BOOT=0, PIN_VIE=38, PIN_5V=4;   // memes broches que la KM271-WiFi v2 de Daniel Glaser
// Puissance Wi-Fi reduite : moins d'appel de courant sur le petit 5 V de la chaudiere
static int mv5=0,mv5min=9999;static wifi_power_t puissance=WIFI_POWER_15dBm;
static void demarrerBLE();
static void demarrerReseau();
static void wifiOk(int){WiFi.setTxPower(puissance);demarrerBLE();demarrerReseau();}
static void wifiEvt(arduino_event_id_t){WiFi.setTxPower(puissance);}      // des l'allumage de la radio
static SemaphoreHandle_t mtx;
static void uartTx(void*,const uint8_t*d,size_t n){Serial1.write(d,n);}
static km::Km271 chaudiere(uartTx,nullptr);
struct Lock{Lock(){xSemaphoreTake(mtx,portMAX_DELAY);}~Lock(){xSemaphoreGive(mtx);}};
static km::State lire(){Lock l;return chaudiere.state();}

static Preferences nvs;
static void baisserPuissance(){                    // memorise : survit aux redemarrages
  if(puissance==WIFI_POWER_8_5dBm)return;
  puissance=puissance==WIFI_POWER_15dBm?WIFI_POWER_11dBm:WIFI_POWER_8_5dBm;nvs.putInt("dBm",(int)puissance);
}
// --- 5 V : mesure continue ; si la tension flechit, la radio emet moins fort.
static void surveille5V(){
  static uint32_t t=0,b=0;
  if(millis()-t<20)return;
  t=millis();
  int v=analogReadMilliVolts(PIN_5V)*2;mv5=v;if(millis()>3000&&v<mv5min)mv5min=v;
  if(millis()-b<30000)return;
  b=millis();
  if(mv5min<4000&&puissance!=WIFI_POWER_8_5dBm){baisserPuissance();WiFi.setTxPower(puissance);
    Serial.printf("5 V faible (%d mV) : puissance Wi-Fi reduite\n",mv5min);mv5min=9999;}
}
// --- Thermometre Bluetooth BTHome (ex. Shelly BLU H&T). Appairage : une pression sur son bouton.
static piece::Regul regul;static String thermo;static int pile=-1;static SemaphoreHandle_t mtxP;
struct LockP{LockP(){xSemaphoreTake(mtxP,portMAX_DELAY);}~LockP(){xSemaphoreGive(mtxP);}};
static void recu(const BLEAdvertisedDevice&d){
  for(size_t i=0;i<d.getServiceDataCount();i++){
    if(!(d.getServiceDataUUID(i)==BLEUUID((uint16_t)0xFCD2)))continue;
    size_t n=0;const uint8_t*p=d.getServiceData(i,&n);piece::Mesure m;if(!piece::lire(p,n,m))continue;
    String a=d.getAddress().toString();LockP l;
    if(!thermo.length()&&m.bouton){thermo=a;nvs.putString("thermo",a);Serial.printf("Thermometre associe : %s\n",a.c_str());}
    if(a!=thermo)continue;
    if(m.batterie>=0)pile=m.batterie;
    if(m.temp)regul.mesure(m.t,millis());
  }
}
static void demarrerBLE(){
  static bool fait=false;if(fait)return;fait=true;
  if(!BLE.begin("KM271-PRO")){Serial.println("Bluetooth indisponible");return;}
  BLEScan s=BLE.getScan();s.setActiveScan(false);s.setFilterDuplicates(false);s.setInterval(100);s.setWindow(60);s.onResult(recu);s.start(30000);
}
static void entretenirBLE(){static uint32_t t=0;if(millis()-t<1000)return;t=millis();if(!BLE)return;
  BLEScan s=BLE.getScan();if(s&&!s.isScanning()){s.clearResults();s.start(30000);}}
static void oublier(const char*){LockP l;thermo="";nvs.remove("thermo");Serial.println("Thermometre oublie. Appuyer sur le bouton du nouveau.");}

static void tacheChaudiere(void*){                 // independante du Wi-Fi : le dialogue ne s'arrete jamais
  for(;;){
    {Lock l;while(Serial1.available())chaudiere.byte(Serial1.read(),millis());chaudiere.tick(millis());}
    digitalWrite(PIN_VIE,lire().link?((millis()/1000)&1):((millis()/100)&1));   // lent = liaison OK, rapide = absente
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}
static void dire(const char*quoi,km::Write w){
  static const char*t[]={"envoye","REFUSE : la commande murale BFU a la main (FERNBED 1 = AN)","REFUSE : chaudiere non connectee","REFUSE : valeur hors limites","REFUSE : file pleine"};
  Serial.printf("%s -> %s\n",quoi,t[(int)w]);
}
template<class A,class B> static void maj(A*c,B v){if(c->template getVal<B>()!=v)c->setVal(v);}

struct Fiche:Service::AccessoryInformation{
  Fiche(const char*nom,const char*serie){new Characteristic::Identify();new Characteristic::Name(nom);
    new Characteristic::Manufacturer("RAGOT Damien");new Characteristic::Model("KM271-PRO");new Characteristic::SerialNumber(serie);new Characteristic::FirmwareRevision("0.4.0");}
};

// Chauffage. Eteint = regime reduit (nuit), Chaud = jour permanent, Auto = programme de la chaudiere.
struct Chauffage:Service::Thermostat{
  SpanCharacteristic*etat,*mode,*temp,*cible,*unite;uint32_t envoi=0;float voulu=0;bool attente=false;
  Chauffage(){
    avant=nvs.getFloat("avant",0);
    etat=new Characteristic::CurrentHeatingCoolingState(0);
    mode=(new Characteristic::TargetHeatingCoolingState(1))->setValidValues(3,0,1,3);
    temp=(new Characteristic::CurrentTemperature(20))->setRange(0,50,0.1);
    cible=(new Characteristic::TargetTemperature(20))->setRange(10,28,0.5);
    unite=new Characteristic::TemperatureDisplayUnits(0);
  }
  uint32_t pas=0,ordre=0;float avant=0;
  void demander(float v){ordre=0;{LockP l;regul.demande(v,millis());}nvs.putFloat("voulu",v);}   // HomeKit ou Home Assistant
  static bool pareil(float a,float b){return fabsf(a-b)<.3f;}
  void reguler(){                                  // seulement si la commande murale est desactivee
    km::State s;bool occupe;{Lock l;s=chaudiere.state();occupe=chaudiere.pending();}
    if(!s.link||!s.haveConfig||!s.haveRemote||s.remote||occupe||(ordre&&millis()-ordre<120000))return;
    float c;
    {LockP l;
      // consigne changee a la main sur la chaudiere (ni notre ordre, ni la valeur d'avant) : nouvelle demande
      if(regul.voulu<10||(!pareil(s.daySet,regul.ecrit)&&!pareil(s.daySet,avant)&&!pareil(s.daySet,regul.voulu))){
        if(regul.voulu<10||regul.ecrit>=10){regul.demande(constrain(s.daySet,10.f,28.f),millis());nvs.putFloat("voulu",regul.voulu);}
        regul.ecrit=s.daySet;nvs.putFloat("ecrit",regul.ecrit);}
      c=regul.calcule(millis(),s.daySet,s.roomTarget>0?s.roomTarget:s.daySet,s.mode);}
    if(c<=0)return;
    km::Write w;{Lock l;w=chaudiere.setDay(c);}dire("Consigne chaudiere",w);
    if(w==km::Write::Queued){LockP l;avant=s.daySet;regul.ecrit=c;nvs.putFloat("avant",avant);nvs.putFloat("ecrit",c);ordre=millis()|1;}
  }
  boolean update() override{
    if(!lire().link)return false;                  // Maison affichera « Aucune reponse »
    if(mode->updated()){int m=mode->getNewVal();km::Write w;{Lock l;w=chaudiere.setMode(m==0?km::NIGHT:m==1?km::DAY:km::AUTO);}dire("Mode chauffage",w);if(w!=km::Write::Queued)return false;}
    if(cible->updated()){
      {Lock l;auto s=chaudiere.state();if(!s.haveRemote||s.remote){dire("Consigne",km::Write::Locked);return false;}}
      voulu=cible->getNewVal<float>();attente=true;envoi=millis();}   // on attend la fin du geste
    return true;
  }
  void loop() override{
    if(attente&&millis()-envoi>1500){attente=false;demander(voulu);}
    if(!attente&&millis()-pas>3000){pas=millis();reguler();}
    if(attente||millis()-envoi<8000||(mode->timeVal()<8000))return;   // laisse la chaudiere confirmer
    auto s=lire();if(!s.link||!s.haveConfig)return;
    float v,t;bool ok;{LockP l;v=regul.voulu;t=regul.temperature();ok=regul.valide(millis());}
    float c=constrain(s.remote?s.roomTarget:v<10?s.daySet:v,10.f,28.f);
    maj(cible,c);
    maj(temp,ok?roundf(t*10)/10:s.haveRoom?s.room:c);   // thermometre Bluetooth, sinon BFU, sinon la consigne
    maj(mode,s.mode==km::NIGHT?0:s.mode==km::DAY?1:3);
    maj(etat,s.burner?1:0);
  }
};
// Ballon d'eau chaude : 50 a 60 C.
struct EauChaude:Service::Thermostat{
  SpanCharacteristic*etat,*mode,*temp,*cible;uint32_t envoi=0;float voulu=0;bool attente=false;
  EauChaude(){
    etat=new Characteristic::CurrentHeatingCoolingState(0);
    mode=(new Characteristic::TargetHeatingCoolingState(3))->setValidValues(3,0,1,3);
    temp=(new Characteristic::CurrentTemperature(50))->setRange(0,100,1);
    cible=(new Characteristic::TargetTemperature(55))->setRange(50,60,1);
    new Characteristic::TemperatureDisplayUnits(0);new Characteristic::ConfiguredName("Eau chaude");
  }
  boolean update() override{
    if(!lire().link)return false;
    if(mode->updated()){int m=mode->getNewVal();km::Write w;{Lock l;w=chaudiere.setWaterMode(m==0?km::NIGHT:m==1?km::DAY:km::AUTO);}dire("Mode eau chaude",w);if(w!=km::Write::Queued)return false;}
    if(cible->updated()){voulu=cible->getNewVal<float>();attente=true;envoi=millis();}
    return true;
  }
  void loop() override{
    if(attente&&millis()-envoi>1500){attente=false;envoi=millis();km::Write w;{Lock l;w=chaudiere.setWater(voulu);}dire("Eau chaude",w);}
    if(attente||millis()-envoi<8000||mode->timeVal()<8000)return;
    auto s=lire();if(!s.link||!s.haveWater)return;
    maj(temp,(float)s.water);if(s.waterSet)maj(cible,constrain((float)s.waterSet,50.f,60.f));
    maj(mode,s.waterMode==km::NIGHT?0:s.waterMode==km::DAY?1:3);maj(etat,s.waterSet&&s.water<s.waterSet&&s.burner?1:0);
  }
};
struct Exterieur:Service::TemperatureSensor{
  SpanCharacteristic*temp;Exterieur(){temp=(new Characteristic::CurrentTemperature(10))->setRange(-40,60,1);}
  void loop() override{auto s=lire();if(s.link&&s.haveOutside)maj(temp,(float)s.outside);}
};
// « Ouvert » = defaut chaudiere ou liaison perdue : activer les notifications dans Maison.
struct Alarme:Service::ContactSensor{
  SpanCharacteristic*c;Alarme(){c=new Characteristic::ContactSensorState(0);}
  void loop() override{auto s=lire();int v=(s.errors||s.remoteFault||(!s.link&&millis()>180000))?1:0;maj(c,v);}
};

// ===== Home Assistant (MQTT). Facultatif : rien ne part tant qu'aucun serveur n'est saisi sur http://<carte>:8080
static Chauffage*chauffage=nullptr;static esp_mqtt_client_handle_t mq=nullptr;static volatile bool mqOk=false,mqAnnoncer=false;
static std::string mqId,mqUri,mqUser,mqPass;static QueueHandle_t ordres;
static void mqEvt(void*,esp_event_base_t,int32_t id,void*data){
  auto e=(esp_mqtt_event_handle_t)data;const std::string b=ha::base(mqId);
  if(id==MQTT_EVENT_CONNECTED){mqOk=true;mqAnnoncer=true;
    esp_mqtt_client_subscribe_single(e->client,(b+"/cmd/+").c_str(),1);esp_mqtt_client_subscribe_single(e->client,"homeassistant/status",0);}
  else if(id==MQTT_EVENT_DISCONNECTED)mqOk=false;
  else if(id==MQTT_EVENT_DATA&&e->topic_len>0&&e->current_data_offset==0&&e->data_len==e->total_data_len){
    std::string t(e->topic,e->topic_len);
    if(t=="homeassistant/status"){mqAnnoncer=true;return;}
    const std::string p=b+"/cmd/";
    if(e->retain||t.compare(0,p.size(),p))return;            // un ordre memorise par le serveur n'est jamais rejoue
    auto o=ha::lire(t.substr(p.size()),e->data,e->data_len);if(o.q!=ha::Quoi::Rien)xQueueSend(ordres,&o,0);
  }
}
static void demarrerMqtt(){
  if(mq){esp_mqtt_client_destroy(mq);mq=nullptr;mqOk=false;}
  if(mqUri.empty())return;
  static std::string lien;lien=ha::base(mqId)+"/lien";
  esp_mqtt_client_config_t c={};c.broker.address.uri=mqUri.c_str();
  if(!mqUser.empty()){c.credentials.username=mqUser.c_str();c.credentials.authentication.password=mqPass.c_str();}
  c.credentials.client_id=mqId.c_str();c.session.last_will.topic=lien.c_str();c.session.last_will.msg="offline";c.session.last_will.qos=1;c.session.last_will.retain=1;
  c.buffer.size=1536;
  mq=esp_mqtt_client_init(&c);if(!mq){Serial.println("Adresse MQTT refusee");return;}
  esp_mqtt_client_register_event(mq,MQTT_EVENT_ANY,mqEvt,nullptr);esp_mqtt_client_start(mq);
}
static void executer(const ha::Ordre&o){
  auto s=lire();km::Write w=km::Write::Queued;
  if(!s.link)w=km::Write::NoLink;
  else if(o.q==ha::Quoi::Temp){if(!s.haveRemote||s.remote)w=km::Write::Locked;else if(chauffage)chauffage->demander(o.v);}
  else{Lock l;w=o.q==ha::Quoi::Mode?chaudiere.setMode((km::Mode)o.v):o.q==ha::Quoi::EauMode?chaudiere.setWaterMode((km::Mode)o.v):chaudiere.setWater(o.v);}
  dire("Home Assistant",w);
}
static void boucleMqtt(){
  ha::Ordre o;while(xQueueReceive(ordres,&o,0))executer(o);
  if(!mq||!mqOk)return;
  static uint32_t t=0;static std::string dernier;static bool lien=false;const std::string b=ha::base(mqId);
  if(mqAnnoncer){mqAnnoncer=false;dernier.clear();lien=false;
    for(int i=0;i<ha::NB;i++){auto a=ha::annonce(i,mqId);esp_mqtt_client_enqueue(mq,a.sujet.c_str(),a.json.c_str(),0,1,1,true);}
    esp_mqtt_client_enqueue(mq,(b+"/lien").c_str(),"offline",0,1,1,true);}
  if(millis()-t<2000)return;
  t=millis();
  ha::Vue v;v.s=lire();{LockP l;bool k=regul.valide(millis());v.haveRoom=k||v.s.haveRoom;v.room=k?regul.temperature():v.s.room;v.voulu=v.s.remote?v.s.roomTarget:regul.voulu;v.pile=pile;}
  v.mv=(mv5+50)/100*100;
  if(v.s.link!=lien){lien=v.s.link;esp_mqtt_client_enqueue(mq,(b+"/lien").c_str(),lien?"online":"offline",0,1,1,true);}
  auto e=ha::etat(v);if(e!=dernier){dernier=e;esp_mqtt_client_enqueue(mq,(b+"/etat").c_str(),e.c_str(),0,0,1,true);}
}
// --- Page de reglage. Modification possible seulement 15 min apres un demarrage (il faut avoir la carte sous la main).
static WebServer web(8080);
static String propre(const std::string&s){String r;for(char c:s){if(c=='<')r+="&lt;";else if(c=='&')r+="&amp;";else if(c=='"')r+="&quot;";else if(c=='\'')r+="&#39;";else r+=c;}return r;}
static bool ouvert(){return millis()<15*60000u;}
static void page(){
  auto s=lire();String h="<!doctype html><html lang=fr><meta charset=utf-8><meta name=viewport content='width=device-width'><title>KM271-PRO</title><style>body{font:16px system-ui;max-width:30em;margin:2em auto;padding:0 1em}input{width:100%;padding:.6em;margin:.2em 0 1em;box-sizing:border-box}button{padding:.7em 1.4em}</style><h1>KM271-PRO</h1><p>Chaudière : ";
  h+=s.link?"connectée":"absente";h+="<br>Home Assistant : ";h+=mqUri.empty()?"non réglé":mqOk?"connecté":"pas de réponse du serveur";h+="<br>Apple HomeKit : toujours actif</p>";
  if(ouvert()){h+="<form method=post action=/mqtt><label>Adresse du serveur MQTT<input name=uri placeholder='mqtt://192.168.1.10:1883' value=\""+propre(mqUri)+"\"></label><label>Utilisateur<input name=user autocomplete=off value=\""+propre(mqUser)+"\"></label><label>Mot de passe<input name=pass type=password autocomplete=new-password placeholder='inchangé si vide'></label><button>Enregistrer</button></form><p>Laisser l'adresse vide pour désactiver.</p>";}
  else h+="<p>Réglages verrouillés. Redémarrer la carte (bouton RESET) pour les modifier pendant 15 minutes.</p>";
  web.send(200,"text/html; charset=utf-8",h);
}
static void enregistrer(){
  if(!ouvert()){web.send(403,"text/plain; charset=utf-8","Réglages verrouillés");return;}
  String o=web.header("Origin");if(o.length()&&o!="http://"+web.header("Host")){web.send(403,"text/plain","Origine refusee");return;}
  String u=web.arg("uri"),n=web.arg("user"),p=web.arg("pass");u.trim();
  if(u.length()&&!u.startsWith("mqtt://"))u="mqtt://"+u;
  if(u.length()>120||n.length()>64||p.length()>64){web.send(400,"text/plain","Trop long");return;}
  if(mq){esp_mqtt_client_destroy(mq);mq=nullptr;mqOk=false;}  // avant de toucher aux textes qu'il utilise
  mqUri=u.c_str();mqUser=n.c_str();if(p.length())mqPass=p.c_str();if(!n.length())mqPass.clear();
  nvs.putString("uri",u);nvs.putString("user",n);nvs.putString("pass",mqPass.c_str());demarrerMqtt();
  web.sendHeader("Location","/");web.send(303);
}
static void demarrerReseau(){
  static bool fait=false;if(fait)return;fait=true;
  const char*h[]={"Origin","Host"};web.collectHeaders(h,2);web.on("/",HTTP_GET,page);web.on("/mqtt",HTTP_POST,enregistrer);web.begin();
  Serial.printf("Reglage Home Assistant : http://%s:8080\n",WiFi.localIP().toString().c_str());demarrerMqtt();
}
static void infos(const char*){auto s=lire();km::Stats t;{Lock l;t=chaudiere.stats();}
  Serial.printf("\nLiaison %s | BFU %s | jour %.1f nuit %.1f mode %u | piece %.1f | eau %u/%u | chaudiere %u | ext %d | bruleur %d | defauts 0x%02X\nBlocs %lu, rejetes %lu, ordres %lu, refuses %lu, reprises %lu\n",
    s.link?"OK":"ABSENTE",s.haveRemote?(s.remote?"ACTIVE (reglages verrouilles)":"inactive"):"?",s.daySet,s.nightSet,s.mode,s.room,s.water,s.waterSet,s.boiler,s.outside,s.burner,s.errors,
    (unsigned long)t.blocks,(unsigned long)t.badBcc,(unsigned long)t.writes,(unsigned long)(t.refused+t.rejected),(unsigned long)t.restarts);
  LockP l;Serial.printf("5 V : %d mV (mini %d) | thermometre %s %s %.1f, pile %d %% | voulu %.1f, envoye %.1f\n",mv5,mv5min,thermo.length()?thermo.c_str():"AUCUN (appuyer sur son bouton)",regul.valide(millis())?"OK":"muet",regul.temperature(),pile,regul.voulu,regul.ecrit);}

void setup(){
  Serial.begin(115200);mtx=xSemaphoreCreateMutex();mtxP=xSemaphoreCreateMutex();
  nvs.begin("km271");puissance=(wifi_power_t)nvs.getInt("dBm",(int)WIFI_POWER_15dBm);
  if(esp_reset_reason()==ESP_RST_BROWNOUT)baisserPuissance();   // redemarrage par manque de tension
  thermo=nvs.getString("thermo","");regul.voulu=nvs.getFloat("voulu",0);regul.ecrit=nvs.getFloat("ecrit",0);
  {uint64_t a=ESP.getEfuseMac();char b[20];snprintf(b,sizeof b,"km271_%02X%02X%02X",(int)(a>>24)&255,(int)(a>>32)&255,(int)(a>>40)&255);mqId=b;}
  mqUri=nvs.getString("uri","").c_str();mqUser=nvs.getString("user","").c_str();mqPass=nvs.getString("pass","").c_str();ordres=xQueueCreate(8,sizeof(ha::Ordre));
  WiFi.onEvent(wifiEvt,ARDUINO_EVENT_WIFI_STA_START);
  Serial1.begin(2400,SERIAL_8N1,PIN_RX,PIN_TX);
  pinMode(PIN_VIE,OUTPUT);
  xTaskCreatePinnedToCore(tacheChaudiere,"km271",4096,nullptr,5,nullptr,0);
  homeSpan.setControlPin(PIN_BOOT);
  homeSpan.setApSSID("Chaudiere-Config");homeSpan.enableAutoStartAP();   // 1er demarrage : reseau Wi-Fi de reglage
  homeSpan.setConnectionCallback(wifiOk);
  homeSpan.setSketchVersion("0.4.0");
  homeSpan.begin(Category::Bridges,"Chaudiere Buderus","KM271-PRO");
  new SpanUserCommand('t',"- oublier le thermometre",oublier);
  new SpanUserCommand('k',"- etat de la chaudiere",infos);
  new SpanAccessory();new Fiche("Chaudiere Buderus","KM271-0001");
  new SpanAccessory();new Fiche("Chauffage","KM271-0002");chauffage=new Chauffage();
  new SpanAccessory();new Fiche("Eau chaude","KM271-0003");new EauChaude();
  new SpanAccessory();new Fiche("Exterieur","KM271-0004");new Exterieur();
  new SpanAccessory();new Fiche("Alarme chaudiere","KM271-0005");new Alarme();
}
void loop(){homeSpan.poll();surveille5V();entretenirBLE();web.handleClient();boucleMqtt();}
