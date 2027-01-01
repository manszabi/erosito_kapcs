#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <functional>
#include "Arduino.h"
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <esp_system.h>
unsigned long T=0; int hiMs=2; bool quiet=false; void (*hook)()=nullptr; long nvsBool=0, nvsUChar=0; int pins[64]; bool mains=true; int rr=ESP_RST_EXT; int ledOnCount=0, prevLed=0;
bool rl1(){return pins[D10];} bool rl2(){return pins[D5];} bool spk(){return pins[D7];}
struct PinInit{ PinInit(){ pins[D0]=1; pins[D8]=1; } } pinInit_;
int prevRL1=0, prevRL2=0;
unsigned long millis(){return (uint32_t)T;}
void step(); void delay(unsigned long ms){ for(unsigned long i=0;i<ms;i++){T++; step();} }
long pinWrites[64]; long badPin=0;
void digitalWrite(int p,int v){ if(p<0||p>=64){ badPin++; return; } pinWrites[p]++; pins[p]=v;}
bool railFail[2]={false,false}; bool railPow=false, railChg=false; unsigned long railUpSince=0, railDownSince=0;
int railPinL=-2, railPinR=-2; extern long badPin;   // a main() allitja be a program lábkiosztásából (AMP_PROTECTION)
std::function<void()> readHook;   // a vezerlo ciklus KOZBEN tortenik valami (masik mag, ms-valtas)
int digitalRead(int p){ if(readHook) readHook(); if(p<0||p>=64){ badPin++; return HIGH; } if(p==railPinL||p==railPinR){ return (railChg && !railFail[p==railPinR]) ? LOW : HIGH; } if(p==D4){ if(mains && rl1()){ return ((T%10)<(unsigned)hiMs)?HIGH:LOW; } return HIGH;} return pins[p]; }
void pinMode(int,int){}
S_ Serial;
long nvsBegins=0; bool Preferences::begin(const char*,bool){ nvsBegins++; static int f=getenv("NVSFAIL")?1:0; return !f;} void Preferences::end(){}
#include <map>
#include <string>
std::map<std::string,uint32_t> nvsNum;
bool Preferences::getBool(const char*k,bool d){ auto it=nvsNum.find(k); return it==nvsNum.end()? d : (bool)it->second;} uint8_t Preferences::getUChar(const char*k,uint8_t d){ auto it=nvsNum.find(k); return it==nvsNum.end()? d : (uint8_t)it->second;}
uint32_t Preferences::getUInt(const char*k,uint32_t d){ auto it=nvsNum.find(k); return it==nvsNum.end()? d : it->second;} size_t Preferences::putUInt(const char*k,uint32_t v){ nvsNum[k]=v; return 4;}
size_t Preferences::putBool(const char*k,bool v){ nvsBool++; nvsNum[k]=v; if(!quiet) printf("  [%7.3f] NVS %s=%d\n",T/1000.0,k,v); return 1;} size_t Preferences::putUChar(const char*k,uint8_t v){ nvsUChar++; nvsNum[k]=v; return 1;}
static unsigned char blob[256]; static size_t blobLen=0; int nvsWrites=0;
std::string evBlob; int evWrites=0;   // eseménynapló ("evlog") külön kulcs
size_t Preferences::putBytes(const char*k,const void*p,size_t n){ nvsWrites++; if(!strcmp(k,"evlog")){ evBlob.assign((const char*)p,n); evWrites++; return n;} memcpy(blob,p,n);blobLen=n;return n;}
size_t Preferences::getBytes(const char*k,void*p,size_t n){ if(!strcmp(k,"evlog")){ if(evBlob.size()!=n) return 0; memcpy(p,evBlob.data(),n); return n;} if(blobLen!=n) return 0; memcpy(p,blob,n); return n;}
#include <deque>
#include <vector>
struct Q{int sz; std::deque<std::vector<char>> d; int cap;}; static Q logq{0,{},0};
QueueHandle_t xQueueCreate(int n,int sz){ static int k=0; if(k++==0){logq.sz=sz;logq.cap=n;return &logq;} Q*q=new Q{sz,{},n}; return q;}
long logNoNl=0; std::string logBad;   // naplósor, amelynek nincs sortörés a végén (levágott üzenet)
bool qFull=false; int xQueueSend(QueueHandle_t h,const void*m,int){ if(h==&logq){ size_t n=strnlen((const char*)m,logq.sz); if(!n||n>=(size_t)logq.sz||((const char*)m)[n-1]!='\n'){ logNoNl++; logBad.assign((const char*)m,n);} } if(h!=&logq){Q*q=(Q*)h; if((int)q->d.size()>=q->cap) return 0; q->d.emplace_back((const char*)m,(const char*)m+q->sz); return 1;} if(qFull) return 0; if(quiet) return 1; printf("  [%7.3f] %s", T/1000.0, (const char*)m); return 1;}
int xQueueReset(QueueHandle_t h){ if(h!=&logq) ((Q*)h)->d.clear(); return 1;}
int xQueueReceive(QueueHandle_t h,void*m,int){ if(h==&logq) return 0; Q*q=(Q*)h; if(q->d.empty()) return 0; memcpy(m,q->d.front().data(),q->sz); q->d.pop_front(); return 1;}
bool inSvc=false; void loop(); void (*svcFn)(void*)=nullptr; bool svcCreateFail=false;
void vTaskDelay(unsigned ms){ if(inSvc) for(unsigned i=0;i<ms;i++) loop(); }   // szerviz-AP task: közben a vezérlés fut
void vTaskDelete(void*){}
int xTaskCreatePinnedToCore(void(*f)(void*),const char*n,int,void*,UBaseType_t,void*,BaseType_t){ if(!strcmp(n,"svc")){ if(svcCreateFail) return 0; svcFn=f; } return 1;}
int xTaskCreate(void(*)(void*),const char*,int,void*,int,void*){return 1;}
#include <esp_task_wdt.h>
esp_err_t esp_task_wdt_init(const esp_task_wdt_config_t*){return 0;} esp_err_t esp_task_wdt_reconfigure(const esp_task_wdt_config_t*){return 0;}
esp_err_t esp_task_wdt_add(void*){return 0;} esp_err_t esp_task_wdt_reset(){return 0;}
esp_reset_reason_t esp_reset_reason(){return (esp_reset_reason_t)rr;}
#include <esp_timer.h>
uint64_t T64=0; int64_t esp_timer_get_time(){return (int64_t)T64*1000;}
#ifndef HB
#define HB 90000
#endif
#ifndef SF
#define SF 2000
#endif
size_t heapBlock=HB; size_t heap_caps_get_free_size(uint32_t); size_t heap_caps_get_minimum_free_size(uint32_t); struct SimRestart{}; int restarts=0; void esp_restart(){ restarts++; throw SimRestart(); } size_t heap_caps_get_largest_free_block(uint32_t){return heapBlock;} void* xTaskGetCurrentTaskHandle(){return (void*)1;} UBaseType_t stackFree=SF; UBaseType_t uxTaskGetStackHighWaterMark(void*){return stackFree;}
uint32_t heapFree=150000, heapMin=120000; uint32_t esp_get_free_heap_size(){return heapFree;} uint32_t esp_get_minimum_free_heap_size(){return heapMin;} size_t heap_caps_get_free_size(uint32_t){return heapFree;} size_t heap_caps_get_minimum_free_size(uint32_t){return heapMin;}
#include <WiFi.h>
#include <mqtt_client.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <map>
// --- szimulált WiFi: a "router" ki-be kapcsolható, a kapcsolat begin() után 3 s-mal jön létre ---
bool routerUp=true; std::string routerSsid="otthon", routerPass="jelszo123"; int beginCount=0; unsigned long beginT=0; std::string curSsid, curPass;
wifi_mode_t curMode=WIFI_OFF; bool apUp=false; int apClients=0; int8_t rssiV=-61;
WiFiClass WiFi; void WiFiClass::persistent(bool){} bool WiFiClass::setHostname(const char*){return true;}
bool WiFiClass::mode(wifi_mode_t m){ if(m!=curMode) printf("  [%7.3f] WIFI mod: %s\n",T/1000.0, m==WIFI_STA?"STA":m==WIFI_AP?"AP":m==WIFI_AP_STA?"AP+STA":"OFF"); curMode=m; if(m==WIFI_STA) apUp=false; return true;}
bool WiFiClass::setAutoReconnect(bool){return true;}
wl_status_t WiFiClass::begin(const char*s_,const char*p_){ beginCount++; beginT=T; curSsid=s_; curPass=p_; return WL_DISCONNECTED;}
bool WiFiClass::setTxPower(wifi_power_t){return true;}
wl_status_t WiFiClass::status(){ bool ok = routerUp && curSsid==routerSsid && curPass==routerPass && T-beginT>=3000 && (curMode==WIFI_STA||curMode==WIFI_AP_STA); return ok?WL_CONNECTED:WL_DISCONNECTED;}
int8_t WiFiClass::RSSI(){return status()==WL_CONNECTED?rssiV:0;}
int discCount=0; unsigned long lastDisc=0; bool WiFiClass::disconnect(bool,bool){ curSsid=""; discCount++; lastDisc=T; return true;}
bool WiFiClass::softAP(const char*n,const char*){ apUp=true; printf("  [%7.3f] AP indul: %s\n",T/1000.0,n); return true;}
IPAddress WiFiClass::softAPIP(){IPAddress a; a.b[0]=192;a.b[1]=168;a.b[2]=4;a.b[3]=1; return a;}
uint8_t WiFiClass::softAPgetStationNum(){return apUp?apClients:0;}
bool WiFiClass::softAPdisconnect(bool){ apUp=false; printf("  [%7.3f] AP leall\n",T/1000.0); return true;}
uint8_t* WiFiClass::macAddress(uint8_t*m){ for(int i=0;i<6;i++) m[i]=0x10+i; return m;}
bool WiFiClass::setSleep(bool){return true;}
bool cfgStatic=false; IPAddress cfgIp; int configCalls=0;
bool WiFiClass::config(IPAddress a, IPAddress, IPAddress, IPAddress, IPAddress){ configCalls++; cfgStatic = a.b[0]!=0; cfgIp=a; return true; }
IPAddress WiFiClass::localIP(){ if(cfgStatic) return cfgIp; IPAddress a; a.b[0]=192;a.b[1]=168;a.b[2]=1;a.b[3]=50; return a;}
// --- szimulált webszerver: a kezelők közvetlenül hívhatók ---
std::map<std::string,std::function<void(void)>> routes; std::function<void(void)> nf; std::map<std::string,std::string> reqArgs; std::string lastBody; int lastCode=0; std::string authPass="";
std::map<std::string,std::function<void(void)>> upRoutes; HTTPUpload curUp; int webStops=0;
WebServer::WebServer(int){} void WebServer::on(const char*u,HTTPMethod,std::function<void(void)> f){routes[u]=f;}
void WebServer::on(const char*u,HTTPMethod,std::function<void(void)> f,std::function<void(void)> up){routes[u]=f; upRoutes[u]=up;}
HTTPUpload& WebServer::upload(){return curUp;} void WebServer::stop(){webStops++;} void WebServer::onNotFound(std::function<void(void)> f){nf=f;}
void WebServer::begin(){} void WebServer::handleClient(){}
bool WebServer::authenticate(const char*u,const char*p){ return std::string(u)=="admin" && authPass==p;}
void WebServer::requestAuthentication(HTTPAuthMethod,const char*,const String&){ lastCode=401; lastBody="AUTH";}
String WebServer::arg(const char*n){ auto it=reqArgs.find(n); return it==reqArgs.end()?String(""):String(it->second);}
void WebServer::send(int c,const char*,const char*b){lastCode=c; lastBody=b;} void WebServer::send(int c,const char*,const String&b){lastCode=c; lastBody=b.s;}
std::string reqCookie; HTTPMethod reqMethod=HTTP_GET; std::map<std::string,std::string> respHdr;
void WebServer::sendHeader(const char*k,const String&v,bool){ respHdr[k]=v.s; }
void WebServer::collectHeaders(const char*[],const size_t){} String WebServer::header(const char*){return String(reqCookie);} bool WebServer::hasHeader(const char*k){ return std::string(k)=="Authorization" && !authPass.empty(); } HTTPMethod WebServer::method(){return reqMethod;}
void WebServer::send_P(int c,const char*,const char*b,size_t n){lastCode=c; lastBody.assign(b,n);}
uint32_t esp_random(){ static uint32_t x=0x12345678; x=x*1664525u+1013904223u; return x; }
bool DNSServer::start(uint16_t,const char*,const IPAddress&){return true;} void DNSServer::stop(){} void DNSServer::processNextRequest(){}
void dumpPage(const char*name){ if(!getenv("DUMP")) return; FILE*f=fopen(name,"w"); if(f){ fputs(lastBody.c_str(),f); fclose(f);} }
void httpReq(const char*u, std::map<std::string,std::string> a, const char*pw, const char*cookie="", HTTPMethod m=HTTP_POST){ reqArgs=a; authPass=pw; reqCookie=cookie; reqMethod=m; respHdr.clear(); lastCode=0; lastBody=""; auto it=routes.find(u); if(it!=routes.end()) it->second(); else if(nf) nf(); }
// --- NVS a "net" névtérhez ---
std::map<std::string,std::string> nvsStr; bool nvsNetExists=false;
bool Preferences::isKey(const char*k){return nvsStr.count(k)>0;}
size_t Preferences::getString(const char*k,char*v,size_t n){ auto it=nvsStr.find(k); if(it==nvsStr.end()) return 0; strlcpy(v,it->second.c_str(),n); return it->second.size();}
size_t Preferences::putString(const char*k,const char*v){ nvsStr[k]=v; return strlen(v);}
bool Preferences::clear(){ nvsStr.clear(); return true;}
FILE *pubLog=nullptr; bool showPub=false;
struct Pub{ std::string t,d; int r; }; std::vector<Pub> pubs; bool pubKeep=false; int mqttStartRc=0, mqttInits=0;   // elküldött MQTT-üzenetek (pubKeep), "STOP" = a kliens leállítása
esp_mqtt_client_handle_t esp_mqtt_client_init(const esp_mqtt_client_config_t*c){ mqttInits++; return strstr(c->broker.address.uri,"://") ? (esp_mqtt_client_handle_t)1 : nullptr; }   // séma nélküli címnél az igazi is NULL-t ad
esp_err_t esp_mqtt_client_register_event(esp_mqtt_client_handle_t, esp_mqtt_event_id_t, esp_event_handler_t, void*){return 0;}
esp_err_t esp_mqtt_client_start(esp_mqtt_client_handle_t){return mqttStartRc;}
esp_err_t esp_mqtt_client_stop(esp_mqtt_client_handle_t){ if(pubKeep) pubs.push_back({"STOP","",0}); return 0;} esp_err_t esp_mqtt_client_destroy(esp_mqtt_client_handle_t){return 0;}
int esp_mqtt_client_subscribe_single(esp_mqtt_client_handle_t, const char*, int){return 1;}
int esp_mqtt_client_enqueue(esp_mqtt_client_handle_t, const char*t, const char*d, int, int, int r, bool){ if(pubKeep) pubs.push_back({t,d,r});
  if(pubLog) fprintf(pubLog,"%s\t%d\t%s\n",t,r,d); if(showPub && strstr(t,"/event")) printf("  [%7.3f] MQTT %s %s\n",T/1000.0,t,d); return 1;}
int esp_mqtt_client_publish(esp_mqtt_client_handle_t c, const char*t, const char*d, int n, int q, int r){ return esp_mqtt_client_enqueue(c,t,d,n,q,r,true);}
#include <Update.h>
#include <esp_ota_ops.h>
UpdateClass Update; bool updBeginOk=true, updEndOk=true, updRunning=false; size_t updBytes=0; int updEnds=0, updAborts=0; bool otaPart=true;
bool UpdateClass::begin(size_t){ if(!updBeginOk) return false; updRunning=true; updBytes=0; return true;}
size_t UpdateClass::write(uint8_t*,size_t n){ updBytes+=n; return n;}
bool UpdateClass::end(bool){ updRunning=false; updEnds++; return updEndOk;}
void UpdateClass::abort(){ updRunning=false; updAborts++;} bool UpdateClass::isRunning(){return updRunning;}
const char* UpdateClass::errorString(){return "sim hiba";}
static esp_partition_t simPart; const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*){ return otaPart?&simPart:nullptr; }
// feltöltés: START, n darab WRITE, END (vagy ABORTED), majd a kérés kezelője; abortAt>=0: annyi darab után megszakad
void httpUpload(const char*u, const char*pw, int chunks, int abortAt=-1, const char*cookie=""){ reqArgs={}; authPass=pw; reqCookie=cookie; reqMethod=HTTP_POST; respHdr.clear(); lastCode=0; lastBody="";
  auto up=upRoutes.find(u); if(up==upRoutes.end()){ lastCode=404; return; }
  curUp.filename="erosito.ino.bin"; curUp.status=UPLOAD_FILE_START; curUp.currentSize=0; up->second();
  for(int i=0;i<chunks;i++){ if(i==abortAt){ curUp.status=UPLOAD_FILE_ABORTED; curUp.currentSize=0; up->second(); break; } curUp.status=UPLOAD_FILE_WRITE; curUp.currentSize=1436; up->second(); }
  if(abortAt<0||abortAt>=chunks){ curUp.status=UPLOAD_FILE_END; curUp.currentSize=0; up->second(); }
  routes[u](); }
#include <ESPmDNS.h>
MDNSResponder MDNS; bool MDNSResponder::begin(const char*){return true;} void MDNSResponder::setInstanceName(String){} bool MDNSResponder::addService(const char*,const char*,uint16_t){return true;} bool MDNSResponder::addServiceTxt(const char*,const char*,const char*,const char*){return true;}
#include "prog.inc"
#if NET_ENABLED
void netPoll(){ netService(); }
void mqttCmd(const char*d){ esp_mqtt_event_t ev={}; ev.topic=(char*)T_CMD; ev.topic_len=strlen(T_CMD); ev.data=(char*)d; ev.data_len=strlen(d); mqttHandler(nullptr,nullptr,MQTT_EVENT_DATA,&ev);}
void mqttConnect(){ esp_mqtt_event_t ev={}; mqttHandler(nullptr,nullptr,MQTT_EVENT_CONNECTED,&ev);}
#endif
std::function<void()> scen;

// ================= terheleses teszt: veletlen bemenetek + invariansok minden ms-ban =================
#include <random>
unsigned long traceFrom=~0UL, traceTo=0;
struct Stress {
  std::mt19937 rng; int bootReason=0; bool armed=false;
  bool btnDown=false; unsigned long btnUntil=0, btnNext=3000, bounceUntil=0;
  unsigned long trgNext=8000, trgBounceUntil=0, chatterUntil=0, chatterNext=0; bool trgWant=false;
  unsigned long mainsUntil=0, mainsNext=30000; bool mainsWant=true;
  unsigned long rl1On=0, rl1Off=0, rl2On=0, lastMainsDown=0, mainsDownSince=0; bool p1=false, p2=false, haveRl1Off=true;
  bool holdManual=false; int faultToggles=0; bool pf=false; int pled=0; unsigned long faultOnSince=0;
  unsigned long dcUntil=0, dcNext=20000, dcLowSince=0, spkOnT=0; bool dcWant=false, ps=false, pfDc=false; long spkOns=0, dcEvents=0, dcGlitches=0, dcFaults=0;
  unsigned long railUntil=0, railNext=30000, railHighSince[2]={0,0}; int railSide=0; bool pfRail=false; long railGlitch=0, railEvents=0, railFaults=0;
  unsigned long lastBtnDownT=0; bool sevPrev=false; long sevBlocks=0;
  bool userOff=false; unsigned long offT=0, onCmdT=0, trgFallT=0, trgLowSince=0; int trgRaw=HIGH; long userOffs=0;   // kezi KI utan nincs onallo bekapcsolas
  long viol=0, ons=0, rl2s=0, fastOffs=0, faultBlinks=0, presses=0, longPresses=0, trgToggles=0, drops=0;
  double u(){ return std::uniform_real_distribution<double>(0,1)(rng); }
  unsigned long r(unsigned long a, unsigned long b){ return std::uniform_int_distribution<unsigned long>(a,b)(rng); }
  void bad(const char* m){ viol++; if(viol<=15) printf("  SERTES @%.3f s: %s (on=%d rl2On=%d fault=%d lockout=%d hold=%d mains=%d)\n",T/1000.0,m,(int)on,(int)rl2On,(int)faultActive,(int)lockoutPending,(int)powerHold,(int)mains); }
} X;

void checkInv(Stress &x){
  // ---- invariansok ----
  bool r1=rl1(), r2=rl2();
  if(!mains){ if(!x.mainsDownSince) x.mainsDownSince=T; x.lastMainsDown=T; } else x.mainsDownSince=0;
  if(r2 && !r1) x.bad("RL2 bekapcsolva RL1 nelkul");
  if(r1 && !x.p1 && x.sevPrev && T - x.lastBtnDownT > 7000) x.bad("bekapcsolas mentett DC / tap hiba mellett, gomb nelkul");
  if(r1 && !x.p1){ x.ons++;
    if(x.haveRl1Off && T - x.rl1Off < MIN_OFF_MS) x.bad("minimalis kikapcsolt ido megsertve");
    if(lockoutPending && lockoutLeft()>0) x.bad("bekapcsolas hiba utani tiltas alatt");
    if(x.bootReason==ESP_RST_POWERON && T < POWERUP_HOLD_MS && !x.holdManual) x.bad("bekapcsolas aramszunet utani varakozas alatt kezi keres nelkul");
    x.rl1On=T; }
  if(r2 && !x.p2){ x.rl2s++;
    if(T - x.rl1On < RL2_DELAY_MS) x.bad("RL2 tul korai (lagyinditas)");
    if(!mains && T - x.mainsDownSince > MAINS_GAP_MS) x.bad("RL2 behuzas halozat nelkul"); x.rl2On=T; }
  if(!r1 && x.p1){
    bool shortRl2 = !x.p2 ? (x.rl2On < x.rl1On) : (T - x.rl2On < RL2_MIN_ON_MS);
    bool fastOk = faultActive || lockoutPending || (T - x.lastMainsDown < 500);
    if(shortRl2){ if(fastOk) x.fastOffs++; else x.bad("kikapcsolas az RL2 2 s-os minimuma elott, hiba nelkul"); }
    x.rl1Off=T; }
  if(r2 && !mains && T - std::max(x.mainsDownSince, x.rl2On) > 40) x.bad("halozatkieses: RL2 40 ms utan is be");
  if(r1 && !mains && T - std::max(x.mainsDownSince, x.rl1On) > 300) x.bad("halozat nelkul: RL1 300 ms utan is be");
  { bool sp=spk(); bool dcl = pins[D0]==LOW;
    if(dcl){ if(!x.dcLowSince) x.dcLowSince=T; } else x.dcLowSince=0;
    if(sp && !(r1 && r2)) x.bad("hangszorok RL1 / RL2 nelkul");
    if(sp && !x.ps){ x.spkOns++; if(T - x.rl2On < SPK_DELAY_MS) x.bad("hangszorok tul koran (RL2 + 1 s elott)"); }
    if(sp && dcl && T - x.dcLowSince > DC_FILTER_MS + 2) x.bad("DC mellett a hangszorok bekapcsolva");
    if(sp && faultActive) x.bad("hiba alatt a hangszorok bekapcsolva");
    bool fdc = faultActive && lastFault==F_DC;
    if(fdc && !x.pfDc){ x.dcFaults++; if(!dcl || T - x.dcLowSince < DC_FILTER_MS) x.bad("DC-hiba rovid tuskere"); }
    x.pfDc=fdc; x.ps=sp; }
  int led=pins[D1];
  if(!faultActive && ledFlashes==0 && !((powerHold || autoPaused() || sevFault) && !on) && !btnResetWindow && led != (int)on) x.bad("LED nem koveti a releket");
  if(faultActive){ if(!x.pf){ x.faultToggles=0; x.faultOnSince=T; } if(led!=x.pled) x.faultToggles++;
    if(r1 && T - x.faultOnSince > FAULT_BLINK_MS + 5) x.bad("hiba-villogas alatt a relek tul sokaig be"); }
  if(!faultActive && x.pf){ x.faultBlinks++; if(x.faultToggles < 6) x.bad("hibanal a LED nem villogott"); }
  if(RAIL_MONITOR){ for(int i=0;i<2;i++){ bool hi = digitalRead(i?PIN_RAIL_R:PIN_RAIL_L)==HIGH; if(hi){ if(!x.railHighSince[i]) x.railHighSince[i]=T; } else x.railHighSince[i]=0; }
    auto hiFor=[&](int i){ return x.railHighSince[i] ? T - x.railHighSince[i] : 0UL; };
    if(spk() && (hiFor(0) > RAIL_FILTER_MS + 2 || hiFor(1) > RAIL_FILTER_MS + 2)) x.bad("hangszorok hianyzo erosito-tap mellett");
    bool fr = faultActive && lastFault==F_RAIL;
    if(fr && !x.pfRail){ x.railFaults++; if(hiFor(0) < RAIL_FILTER_MS && hiFor(1) < RAIL_FILTER_MS) x.bad("tap-hiba rovid tuskere"); }
    x.pfRail=fr; }
  if(sevFault && !x.sevPrev) x.sevBlocks++;
  x.sevPrev = sevFault!=0;
  x.pf=faultActive; x.pled=led; x.p1=r1; x.p2=r2;
}

void stressHook(){
  Stress &x = X;
  // ---- gomb: rovid / hosszu / nagyon hosszu (beragadas), sorozatok, pergessel ----
  if(!x.btnDown && T>=x.btnNext){
    double k=x.u(); unsigned long dur = k<0.55? x.r(60,300) : k<0.83? x.r(450,1500) : k<0.85? x.r(4800,8300) : k<0.97? x.r(300,460) : x.r(9000,14000);
    x.btnDown=true; x.lastBtnDownT=T; x.btnUntil=T+dur; x.bounceUntil=T+x.r(0,15); x.presses++;
    if(dur>=430){ x.longPresses++; if(powerHold) x.holdManual=true; }
  }
  if(x.btnDown && T>=x.btnUntil){ x.btnDown=false; x.lastBtnDownT=T; x.bounceUntil=T+x.r(0,15); x.btnNext=T+(x.u()<0.35? x.r(120,700) : x.r(2000,40000)); }
  pins[PIN_BTN] = (T<x.bounceUntil) ? (x.rng()&1) : (x.btnDown?LOW:HIGH);
  // ---- trigger: veletlen valtasok pergessel, idonkent zajos sorozat ----
  if(T>=x.trgNext){ x.trgWant=!x.trgWant; x.trgToggles++; x.trgBounceUntil=T+x.r(0,20); x.trgNext=T+(x.u()<0.06? x.r(50,600) : x.r(3000,60000)); }
  if(T>=x.chatterNext){ if(x.u()<0.08) x.chatterUntil=T+x.r(500,2500); x.chatterNext=T+x.r(20000,120000); }
  bool tv = x.trgWant;
  if(T<x.chatterUntil) tv = ((T/ (40+ (x.chatterUntil%90)))&1);
  pins[D3] = (T<x.trgBounceUntil) ? (x.rng()&1) : (tv?LOW:HIGH);
  // ---- halozat: rovid tuske / kozepes / hosszu kieses ----
  if(x.mainsWant && T>=x.mainsNext){ double k=x.u(); unsigned long d = k<0.5? x.r(3,15) : k<0.8? x.r(30,400) : x.r(1000,8000);
    x.mainsWant=false; x.mainsUntil=T+d; x.drops++; }
  if(!x.mainsWant && T>=x.mainsUntil){ x.mainsWant=true; x.mainsNext=T+x.r(20000,200000); }
  mains = x.mainsWant;
  // ---- tavoli es soros parancsok ----
  if(x.r(0,40000)==0){ remoteOnReq=true; if(powerHold) x.holdManual=true; }
  if(x.r(0,40000)==0) remoteOffReq=true;
  if(x.r(0,90000)==0) remoteTrigReq = x.rng()&1;
  if(x.r(0,20000)==0) statusReq=true;
  if(x.r(0,30000)==0) healthReq=true;
  if(T>=traceFrom && T<=traceTo){ static int pr1=-1,pr2=-1,pm=-1; if(rl1()!=pr1||rl2()!=pr2||(int)mains!=pm){ printf("    t=%.3f RL1=%d RL2=%d halozat=%d fault=%d lastFault=%d on=%d fbConfirmed=%d\n",T/1000.0,rl1(),rl2(),(int)mains,(int)faultActive,lastFault,(int)on,(int)fbConfirmed); pr1=rl1(); pr2=rl2(); pm=mains; } }
  if(!x.armed) return;
  // ---- kezi KI (gomb / tavoli) utan csak uj trigger el, gomb vagy tavoli BE kapcsolhat be (a gomb: aktiv triggernel, hiba es kieses nelkul elengedo rele) ----
  { int t=pins[D3]; if(t==LOW && x.trgRaw==HIGH){ x.trgFallT=T; x.trgLowSince=T; } if(t==HIGH) x.trgLowSince=0; x.trgRaw=t;
    bool r1=rl1();
    if(remoteOffReq){ x.userOff=true; x.offT=T; }
    else if(!r1 && x.p1 && !faultActive && !lockoutPending && mains && T-x.lastMainsDown>500 && x.trgLowSince && T-x.trgLowSince>4000){ x.userOff=true; x.offT=T; x.userOffs++; }
    if(remoteOnReq && !remoteOffReq) x.onCmdT=T;
    if(r1 && !x.p1){ if(x.userOff && x.onCmdT<x.offT && x.trgFallT+200<x.offT && x.lastBtnDownT+200<x.offT) x.bad("kezi KI utan magatol bekapcsolt"); x.userOff=false; } }
  checkInv(x);
  // ---- erosito-tap: kieses bekapcsolt allapotban (tuske < 50 ms vagy valodi) ----
  if(!railFail[0] && !railFail[1] && T>=x.railNext){ if(rl1() && railChg){ double k=x.u(); unsigned long d = k<0.5? x.r(1,40) : x.r(80,4000); x.railSide=x.rng()%3; x.railUntil=T+d; if(d<=40) x.railGlitch++; else x.railEvents++;
      railFail[0] = x.railSide!=1; railFail[1] = x.railSide!=0; } x.railNext=T+x.r(20000,200000); }
  if((railFail[0]||railFail[1]) && T>=x.railUntil){ railFail[0]=railFail[1]=false; }
  // ---- hangszorovedo: DC csak bekapcsolt erositonel; tuske (<15 ms) vagy valodi DC ----
  if(!x.dcWant && T>=x.dcNext){ if(rl1()){ double k=x.u(); unsigned long d = k<0.6? x.r(1,15) : x.r(40,3000); x.dcWant=true; x.dcUntil=T+d; if(d<=15) x.dcGlitches++; else x.dcEvents++; } x.dcNext=T+x.r(15000,150000); }
  if(x.dcWant && (T>=x.dcUntil || !rl1())){ x.dcWant=false; }
  pins[D0] = x.dcWant ? LOW : HIGH;
}

void step(){
  T64++;
  { bool pw = rl1() && mains; if(pw && !railPow){ railPow=true; railUpSince=T; } if(!pw && railPow){ railPow=false; railDownSince=T; }
    if(railPow && T-railUpSince>=800) railChg=true; if(!railPow && T-railDownSince>=1500) railChg=false; }
  if(scen) scen();
  if(hook) hook();
  if(!quiet && (rl1()!=prevRL1||rl2()!=prevRL2)){ printf("  [%7.3f] >>> HW: RL1=%d RL2=%d\n",T/1000.0,rl1(),rl2()); prevRL1=rl1(); prevRL2=rl2(); }
  if(pins[D1] && !prevLed) ledOnCount++; prevLed=pins[D1]; prevRL1=rl1(); prevRL2=rl2();
}
void run(unsigned long until){ while(T<until){ loop(); } }
void tempPin(bool hot){ pins[D8] = (hot != TEMP_SWITCH_NC) ? LOW : HIGH; }   // hűtőborda: NC kapcsoló hidegen LOW, melegen HIGH
void setBtn(bool down){ pins[PIN_BTN]=down?LOW:HIGH; } void setTrig(bool a){ pins[D3]=a?LOW:HIGH; }
#include "week.inc"
int main(int argc,char**argv){
  int sc=atoi(argv[1]);
  if(RAIL_MONITOR){ railPinL=PIN_RAIL_L; railPinR=PIN_RAIL_R; }
  if(TEMP_MONITOR) tempPin(false);
  if(sc==68) return weekMain(argc,argv);
  pins[PIN_BTN]=HIGH; pins[D3]=HIGH;
  if(sc==1){ puts("== S1: POWERON, trigger aktiv -> 120 s varakozas, LED felvillan, gomb hatastalan");
    rr=ESP_RST_POWERON; setTrig(true);
    scen=[]{ if(T==30000) setBtn(true); if(T==31000) setBtn(false); };
    setup(); run(125000); printf("  LED felvillanasok: %d\n", ledOnCount); }
  if(sc==2){ puts("== S2: EXT reset, trigger aktiv -> be 5 s-nal; trigger elmegy 5.5 s-nal -> RL2 6 s, KI 8 s");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==5500) setTrig(false); };
    setup(); run(10000); }
  if(sc==3){ puts("== S3: halozatkieses bekapcsolva 20.000-20.300 s -> azonnal KI, 5 s utan aktiv triggerre ujra be");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==20000) mains=false; if(T==20300) mains=true; };
    setup(); run(28000); }
  if(sc==4){ puts("== S4: gomb KI 7.0 s-nal (RL2 6.0 s-tol) -> KI 8.0 s; kozben nyomasok hatastalanok; 9 s-nal hosszu nyomas -> BE 13.0 s");
    rr=ESP_RST_EXT; setTrig(false);
    scen=[]{ if(T==500) setBtn(true); if(T==1200) setBtn(false);
             if(T==7000) setBtn(true); if(T==7600) setBtn(false);
             if(T==7700) setBtn(true); if(T==7800) setBtn(false);
             if(T==9000) setBtn(true); if(T==9600) setBtn(false);
             if(T==10000) setBtn(true); if(T==10700) setBtn(false); };
    setup(); run(15000); }
  if(sc==5){ puts("== S5: watchdog reset a varakozas alatt (RTC: 60 s maradt) -> nem kapcsol be azonnal, 60 s-nal be");
    rr=ESP_RST_TASK_WDT; setTrig(true); holdSave(60000);
    setup(); run(63000); }
  if(sc==6){ puts("== S6: kieses ujrakapcsolas, de a halozat nem jon vissza -> F_NOMAINS, nincs tobb probalkozas");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==20000) mains=false; };
    setup(); run(40000); }
  if(sc==8){ puts("== S8: gombos KI fuggoben (RL2 minimum), kozben halozatkieses -> azonnal KI, NINCS ujrakapcsolas (trigger aktiv)");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==6500) setBtn(true); if(T==7100) setBtn(false); if(T==7500) mains=false; if(T==7700) mains=true; };
    setup(); run(15000); }
  if(sc==9){ puts("== S9: 3 rovid nyomas (bemenet-hiba, relek BE villogas alatt), kozben kieses -> azonnal KI");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==8000) setBtn(true); if(T==8100) setBtn(false); if(T==8250) setBtn(true); if(T==8350) setBtn(false);
             if(T==8500) setBtn(true); if(T==8600) setBtn(false); if(T==8900) mains=false; if(T==9200) mains=true; };
    setup(); run(16000); }
  if(sc==10){ puts("== S10: kieses ujrakapcsolas kozben is nincs halozat -> F_NOMAINS NEM kerul NVS-be; ujabb kieses utan sem marad tiltva");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==20000) mains=false; if(T==30000) mains=true; };
    setup(); run(32000); printf("  storedFault=%d (0 = nincs mentve)\n", storedFault); }
  if(sc==11){ puts("== S11: kieses utan a bemenet-hibafigyeles nem szunetel (3 rovid nyomas 22 s-nal -> hiba)");
    rr=ESP_RST_EXT; setTrig(false);
    scen=[]{ if(T==500) setBtn(true); if(T==1200) setBtn(false); if(T==20000) mains=false; if(T==20300) mains=true;
             if(T==22000) setBtn(true); if(T==22100) setBtn(false); if(T==22250) setBtn(true); if(T==22350) setBtn(false);
             if(T==22500) setBtn(true); if(T==22600) setBtn(false); };
    setup(); run(25000); }
  if(sc==12){ puts("== S12: aramszunet, 30 s-nal hosszu nyomas -> BE; 40 s / 50 s nyomas hatastalan; 60 s kieses -> KI; trigger nem aktiv");
    rr=ESP_RST_POWERON; setTrig(false);
    scen=[]{ if(T==30000) setBtn(true); if(T==30600) setBtn(false);
             if(T==40000) setBtn(true); if(T==40600) setBtn(false);
             if(T==50000) setBtn(true); if(T==50600) setBtn(false);
             if(T==60000) mains=false; if(T==60300) mains=true; };
    setup(); run(125000); }
  if(sc==13){ puts("== S13: aramszunet, 2 s-nal hosszu nyomas (MIN_OFF a boottol) -> BE 5 s-nal; varakozas vegen nyomas -> KI normalisan");
    rr=ESP_RST_POWERON; setTrig(true);
    scen=[]{ if(T==2000) setBtn(true); if(T==2600) setBtn(false);
             if(T==121000) setBtn(true); if(T==121600) setBtn(false); };
    setup(); run(124000); }
  if(sc==14){ puts("== S14: 6 ep ciklus (alapertek), majd az opto gyengul (LOW ~16/40), 5 ciklus -> figyelmeztetes");
    rr=ESP_RST_EXT; setTrig(false);
    scen=[]{ unsigned long c=T/70000, t=T%70000;
             if(t==6000) setTrig(true); if(t==66000) setTrig(false);
             if(T==6*70000) hiMs=6; };
    setup(); run(6*70000); healthReq=true; run(6*70000+100);
    run(12*70000); healthReq=true; run(12*70000+100); statusReq=true; run(12*70000+1200);
    printf("  NVS stats irasok: %d\n", nvsWrites); }
  if(sc==15){ puts("== S15: rele 80%% (79999 -> 80000) figyelmeztetes, majd 'R' nullazas");
    rr=ESP_RST_EXT; setTrig(true);
    setup(); st.relayCount=79999; run(8000); healthReq=true; run(8100); relayReq=true; run(8200); run(9300); healthReq=true; run(9400); }
  if(sc==16){ puts("== S16: a soros kimenet beragadt (a sor mindig tele) -> a vezerles ugyanugy fut");
    qFull=true; rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ if(T==5500) setTrig(false); if(T==20000) setTrig(true); if(T==30000) mains=false; if(T==30300) mains=true; };
    setup(); run(40000); printf("  elveszett uzenetek (szamlalo): %lu + mar jelentett\n", logDropped); }
  if(sc==17){ puts("== S17: 25 napig bekapcsolva, utana a trigger elmegy -> azonnal KI kell");
    rr=ESP_RST_EXT; setTrig(true);
    setup(); run(10000); T += 25UL*86400000UL; run(T+2000); printf("  most: %.3f nap\n", T/86400000.0);
    unsigned long t0=T; setTrig(false); run(T+10000); printf("  RL1=%d (0 = kikapcsolt), %lu ms-mal a trigger utan ellenorizve\n", rl1(), T-t0); }
  if(sc==18){ puts("== S18: a millis() tulcsordulasa (49,7 nap) korul: be / ki / kieses / hossz. nyomas");
    rr=ESP_RST_EXT; setTrig(false);
    setup(); run(6000); T = 4294967296UL - 8000; run(T+100);
    scen=[]{ uint32_t m=(uint32_t)T;
             if(m==4294967296UL-5000) setTrig(true);
             if(m==3000) setTrig(false);
             if(m==12000) setTrig(true);
             if(m==20000) mains=false; if(m==20300) mains=true;
             if(m==40000) setBtn(true); if(m==40600) setBtn(false); };
    run(T+60000); }
  if(sc==19){ puts("== S19: 60 napig kikapcsolva (tulcsordulason at), utana trigger -> azonnal BE (nincs hamis 5 s varakozas)");
    rr=ESP_RST_EXT; setTrig(false);
    setup(); run(10000); setTrig(true); run(20000); setTrig(false); run(30000);
    T += 60UL*86400000UL; run(T+1000); unsigned long t0=T; setTrig(true); run(T+3000);
    printf("  RL1=%d, a trigger utan %s\n", rl1(), rl1() ? "bekapcsolt" : "NEM kapcsolt be"); }
#if NET_ENABLED
  if(sc==20){ puts("== S20: Home Assistant: discovery + allapot + esemenyek, tavoli BE/KI, varakozas alatt tavoli BE egyszer");
    pubLog=fopen("pub.txt","w"); showPub=true;
    rr=ESP_RST_POWERON; setTrig(false);
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri","mqtt://192.168.1.10:1883"},{"mqttUser","u"},{"mqttPass","p"},{"webPass","admin1234"}}; setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=100){lp=T; netPoll(); if(mqtt && !mqttUp) mqttConnect();}
             if(T==20000) mqttCmd("ON");      // varakozas alatt: egyszer
             if(T==30000) mqttCmd("OFF");     // KI (RL2 min. utan)
             if(T==40000) mqttCmd("ON");      // varakozas alatt mar felhasznalva -> hatastalan
             if(T==130000) mqttCmd("ON");     // varakozas utan: mint a gomb
             if(T==131000) mqttCmd("ON");     // mar be: hatastalan
             if(T==140000) mqttCmd("OFF");
             if(T==141000) mqttCmd("ON");     // min. kikapcsolt ido alatt: fuggo
             if(T==142000) mqttCmd("OFF");    // fuggo bekapcsolas torlese
             if(T==160000) mains=false; if(T==160300) mains=true; };
    run(150000); mqttCmd("ON"); run(170000); fclose(pubLog); }
#endif
#if NET_ENABLED
  if(sc==21){ puts("== S21: nincs WiFi beallitas -> azonnal AP; weboldalon mentes -> csatlakozik, AP 60 s mulva leall; a relek nem erintettek");
    rr=ESP_RST_EXT; setTrig(true); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();}
             if(T==5500){ apClients=1; puts("  (telefon csatlakozik az AP-ra)"); }
             if(T==20000){ httpReq("/api/config",{{"ssid","x"}},"rossz"); printf("  rossz jelszo: HTTP %d\n",lastCode);
                           httpReq("/api/config",{{"ssid","otthon"},{"pass","jelszo123"},{"mqtt_uri",""},{"mqtt_user",""}},"erosito123");
                           printf("  mentes: HTTP %d, NVS ssid=%s\n",lastCode,nvsStr["ssid"].c_str()); }
             if(T==40000){ apClients=0; puts("  (telefon lecsatlakozik)"); } };
    run(110000); printf("  WiFi: %s, AP: %s, begin hivasok: %d\n", WiFi.status()==WL_CONNECTED?"csatlakozva":"nincs", apUp?"fut":"all", beginCount); }
  if(sc==22){ puts("== S22: aramszunet utan a router lassabban indul (90 s) -> 30 s utan AP, 30 s-onkent ujraprobal, csatlakozas utan az AP leall");
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    routerUp=false; rr=ESP_RST_POWERON; setTrig(true); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();} if(T==90000){routerUp=true; puts("  (router elindult)");} };
    run(200000); printf("  WiFi: %s, AP: %s, begin hivasok: %d\n", WiFi.status()==WL_CONNECTED?"csatlakozva":"nincs", apUp?"fut":"all", beginCount); }
  if(sc==23){ puts("== S23: weboldal: BE / KI / trigger figyeles, statusz JSON, idezojeles SSID");
    nvsStr={{"ssid","o\"tt\\hon"},{"pass","x"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();}
             if(T==6000) httpReq("/api/power",{{"state","on"}},"admin1234");
             if(T==10000) httpReq("/api/power",{{"state","off"}},"admin1234");
             if(T==12000) httpReq("/api/trigger",{{"enabled","0"}},"admin1234");
             if(T==13000) httpReq("/api/trigger",{{"enabled","0"}},"admin1234");
             if(T==14000) httpReq("/api/trigger",{{"enabled","1"}},"admin1234");
             if(T==15000){ httpReq("/api/status",{},"admin1234"); FILE*f=fopen("status.json","w"); fputs(lastBody.c_str(),f); fclose(f); }
             if(T==15001){ httpReq("/api/status",{},""); printf("  jelszo nelkul: HTTP %d\n",lastCode);} };
    run(16000); }
  if(sc==24){ puts("== S24: a telefon megjegyezte az AP-t es rajta marad; a router 40-200 s kozott nem elerheto -> kliens mellett is ujraprobal (5 percenkent)");
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();}
             if(T==40000){routerUp=false; curSsid=""; puts("  (router leall)");} if(T==75000){apClients=1; puts("  (telefon raall az AP-ra, es ott marad)");}
             if(T==200000){routerUp=true; puts("  (router ujra el)");} };
    run(800000); printf("  WiFi: %s, AP: %s (kliens: %d), begin hivasok: %d\n", WiFi.status()==WL_CONNECTED?"csatlakozva":"nincs", apUp?"fut":"all", apClients, beginCount); }
  if(sc==25){ puts("== S25: 60 napos futas: futasido es esemeny-eletkor; heap figyelmeztetes");
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri","mqtt://x"},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    pubLog=fopen("pub25.txt","w"); rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=100){lp=T; netPoll();} };
    run(10000); T += 60UL*86400000UL; T64 += 60ULL*86400000ULL; heapMin=15000;
    unsigned long t0=T; setBtn(true); run(t0+600); setBtn(false); run(t0+2000);   // esemeny MQTT nelkul (meg nem csatlakozott)
    mqttConnect(); run(t0+3000);
    httpReq("/api/status",{},"admin1234"); FILE*f=fopen("status25.json","w"); fputs(lastBody.c_str(),f); fclose(f); fclose(pubLog);
    healthReq=true; run(t0+4500); }
  if(sc==26){ puts("== S26: bejelentkezes sutivel (kezdokepernyos webapp), Basic (iOS-app), jelszocsere, ikon, manifest");
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    printf("  token NVS-ben: %s\n", nvsStr.count("token")?"van":"NINCS");
    httpReq("/",{},"","",HTTP_GET); printf("  / belepes nelkul: HTTP %d -> %s\n",lastCode,respHdr["Location"].c_str());
    httpReq("/api/status",{},"","",HTTP_GET); printf("  /api/status belepes nelkul: HTTP %d\n",lastCode);
    httpReq("/login",{},"","",HTTP_GET); printf("  /login GET: HTTP %d, urlap: %s\n",lastCode, lastBody.find("name=\"pw\"")!=std::string::npos?"van":"NINCS");
    httpReq("/login",{{"pw","rossz"}},"","",HTTP_POST); printf("  rossz jelszo: HTTP %d, uzenet: %s\n",lastCode, lastBody.find("Hibás jelszó")!=std::string::npos?"van":"NINCS");
    httpReq("/login",{{"pw","admin1234"}},"","",HTTP_POST); std::string sc=respHdr["Set-Cookie"]; printf("  jo jelszo: HTTP %d -> %s, suti: %.45s...\n",lastCode,respHdr["Location"].c_str(),sc.c_str());
    std::string ck=sc.substr(0,sc.find(';'));
    httpReq("/",{},"",ck.c_str(),HTTP_GET); printf("  / sutivel: HTTP %d\n",lastCode);
    httpReq("/api/status",{},"",ck.c_str(),HTTP_GET); printf("  /api/status sutivel: HTTP %d\n",lastCode);
    httpReq("/api/status",{},"admin1234","",HTTP_GET); printf("  /api/status Basic jelszoval (iOS-app): HTTP %d\n",lastCode);
    httpReq("/api/config",{{"ssid","otthon"},{"mqtt_uri",""},{"mqtt_user",""},{"web_pass","ujjelszo99"}},"",ck.c_str(),HTTP_POST);
    std::string sc2=respHdr["Set-Cookie"]; std::string ck2=sc2.substr(0,sc2.find(';')); printf("  jelszocsere: HTTP %d, uj suti: %s\n",lastCode, (ck2!=ck && !ck2.empty())?"igen":"NEM");
    httpReq("/api/status",{},"",ck.c_str(),HTTP_GET); printf("  regi sutivel: HTTP %d\n",lastCode);
    httpReq("/api/status",{},"",ck2.c_str(),HTTP_GET); printf("  uj sutivel: HTTP %d\n",lastCode);
    httpReq("/logout",{},"",ck2.c_str(),HTTP_GET); printf("  kijelentkezes: HTTP %d, suti: %s\n",lastCode,respHdr["Set-Cookie"].c_str());
    httpReq("/apple-touch-icon.png",{},"","",HTTP_GET); printf("  ikon belepes nelkul: HTTP %d, %zu bajt, PNG: %s\n",lastCode,lastBody.size(), lastBody.compare(1,3,"PNG")==0?"igen":"NEM");
    httpReq("/manifest.json",{},"","",HTTP_GET); FILE*f=fopen("manifest.json","w"); fputs(lastBody.c_str(),f); fclose(f);
    httpReq("/",{},"","",HTTP_GET); httpReq("/",{},"ujjelszo99","",HTTP_GET); printf("  / Basic jelszoval: HTTP %d\n",lastCode);
    FILE*g=fopen("page.html","w"); fputs(lastBody.c_str(),g); fclose(g); }
  if(sc==27){ puts("== S27: fix IP weboldalrol es appbol; hibas beallitas -> a regi marad; a relek nem erintettek");
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(true); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();}
      auto st=[](const char*t){ httpReq("/api/status",{},"admin1234","",HTTP_GET); size_t a=lastBody.find("\"ip\":"); size_t m=lastBody.find("\"ip_mode\":"); size_t e=lastBody.find("\"ip_error\":");
        printf("  [%7.3f] %s: %s | %s | %s\n",T/1000.0,t,lastBody.substr(a,22).c_str(),lastBody.substr(m,25).c_str(),lastBody.substr(e,50).c_str()); };
      if(T==8000) st("indulas (DHCP)");
      if(T==10000){ httpReq("/api/config",{{"ssid","otthon"},{"mqtt_uri",""},{"mqtt_user",""},{"ip_mode","fix"},{"ip","192.168.01.77"},{"gw","192.168.1.1"},{"mask",""},{"dns",""}},"admin1234");
                    printf("  weboldal mentes: HTTP %d, NVS ip=%s gw=%s mask=%s, atiranyitas: %s\n",lastCode,nvsStr["ip"].c_str(),nvsStr["gw"].c_str(),nvsStr["mask"].c_str(), lastBody.find("url=http://192.168.1.77/")!=std::string::npos?"az uj cimre":"NEM"); }
      if(T==16000) st("fix IP utan");
      if(T==18000){ httpReq("/api/config",{{"json","1"},{"ip_mode","fix"},{"ip","192.168.1.80"},{"gw","192.168.2.1"}},"admin1234"); printf("  app, hibas atjaro: %s\n",lastBody.c_str()); }
      if(T==24000) st("hibas beallitas utan");
      if(T==26000){ httpReq("/api/config",{{"json","1"},{"ip_mode","fix"},{"ip","192.168.1.90"},{"gw","192.168.1.1"},{"mask","255.255.255.0"},{"dns","1.1.1.1"}},"admin1234"); printf("  app, jo: %s\n",lastBody.c_str()); }
      if(T==32000) st("app utan");
      if(T==34000){ httpReq("/api/config",{{"json","1"},{"ip_mode","dhcp"}},"admin1234"); printf("  app, ures IP: %s\n",lastBody.c_str()); }
      if(T==40000) st("vissza DHCP-re"); };
    run(41000); printf("  WiFi.config hivasok: %d\n", configCalls); }
  if(sc==28){ puts("== S28: csak MQTT-modositas nem bontja a WiFit; WiFi-valtas 1,5 s-mal a valasz utan; hibas kerdesre 400");
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();}
      if(T==8000){ int d0=discCount; httpReq("/api/config",{{"ssid","otthon"},{"mqtt_uri","mqtt://192.168.1.10:1883"},{"mqtt_user","u"}},"admin1234");
                   printf("  csak MQTT mentve: HTTP %d, valasz: %s\n", lastCode, lastBody.find("újracsatlakozik")!=std::string::npos?"ujracsatlakozas":"mentve (WiFi marad)"); (void)d0; }
      if(T==12000) printf("  WiFi bontasok az MQTT-mentes utan: %d (vart: 0)\n", discCount);
      if(T==14000){ httpReq("/api/config",{{"json","1"},{"ip_mode","fix"},{"ip","192.168.1.90"},{"gw","192.168.1.1"}},"admin1234"); printf("  [%7.3f] IP mentve, valasz kiment: HTTP %d\n",T/1000.0,lastCode); }
      if(T==18000) printf("  WiFi bontas ideje: %.3f s (a valasz utan %.1f s)\n", lastDisc/1000.0, (lastDisc-14000)/1000.0);
      if(T==19000){ httpReq("/api/trigger",{},"admin1234"); printf("  /api/trigger parameter nelkul: HTTP %d, trigger figyeles: %s\n",lastCode, trigOff?"KI (HIBA)":"marad BE"); }
      if(T==19001){ httpReq("/api/power",{{"state","xyz"}},"admin1234"); printf("  /api/power state=xyz: HTTP %d\n",lastCode); } };
    run(20000); }
  if(sc==63){   // memoria: 30 nap app-lekerdezes, weboldal, mentesek, WiFi / MQTT kiesesek; heap naponta
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri","mqtt://x"},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    quiet=true; rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; setTrig(false); X.rng.seed(5); setup(); netInit();
    int days = argc>2 ? atoi(argv[2]) : 30; long reqs=0, saves=0, drops=0;
    size_t h1=0; size_t hmax=0;
    for(int d=0; d<days; d++){
      unsigned long dayEnd = T + 86400000UL;
      while(T<dayEnd){
        loop();
        if(T%100==0){ netPoll(); if(mqtt && !mqttUp && routerUp) mqttConnect(); }
        if(T%2000==0){ httpReq("/api/status",{},"admin1234","",HTTP_GET); reqs++; }
        if(T%60000==7){ httpReq("/",{},"","",HTTP_GET); httpReq("/login",{},"","",HTTP_GET); httpReq("/login",{{"pw","rossz"}},"","",HTTP_POST); httpReq("/manifest.json",{},"","",HTTP_GET); httpReq("/api/id",{},"","",HTTP_GET); httpReq("/nincs",{},"","",HTTP_GET); }
        if(T%300000==11){ httpReq("/api/power",{{"state", (T/300000)&1?"on":"off"}},"admin1234"); httpReq("/api/trigger",{{"enabled",(T/600000)&1?"0":"1"}},"admin1234"); }
        if(T%3600000==13){ httpReq("/api/config",{{"ssid","otthon"},{"pass","jelszo123"},{"mqtt_uri",(T/3600000)&1?"mqtt://x":"mqtt://y"},{"mqtt_user",""}},"admin1234"); saves++; }
        if(T%7200000==17){ httpReq("/api/config",{{"json","1"},{"ip_mode",(T/7200000)&1?"fix":"dhcp"},{"ip","192.168.1.77"},{"gw","192.168.1.1"}},"admin1234"); saves++; }
        if(T%5400000==19){ routerUp=false; drops++; }
        if(T%5400000==19+120000){ routerUp=true; }
        if(T%900000==23){ esp_mqtt_event_t ev={}; mqttHandler(nullptr,nullptr,MQTT_EVENT_DISCONNECTED,&ev); }
        if(T%10000==29){ setTrig(!pins[D3]==0); }
      }
      struct mallinfo2 mi = mallinfo2(); size_t h = mi.uordblks;
      if(d==0) h1=h; if(h>hmax) hmax=h;
      if(d==0||d==1||d==days-1||d%10==9) printf("  nap %2d: heap foglalt %zu bajt\n", d+1, h);
    }
    printf("63: %d nap, %ld lekerdezes, %ld mentes, %ld WiFi-kieses; heap 1. nap %zu, max %zu, vege %zu -> %s\n", days, reqs, saves, drops, h1, hmax,
      mallinfo2().uordblks, (mallinfo2().uordblks <= h1 + 256) ? "NEM NO" : "NO!");
    return 0; }
#endif
  if(sc==60){   // argv: 60 <seed> <ora> <reset ok: 1=tapfeltoltes 2=kulso 7=watchdog>
    X.rng.seed(atoi(argv[2])); if(argc>6){ traceFrom=atol(argv[5]); traceTo=atol(argv[6]); } double hours=atof(argv[3]); rr=argc>4?atoi(argv[4]):ESP_RST_EXT; X.bootReason=rr;
    quiet=true; pins[PIN_BTN]=HIGH; pins[D3]=HIGH; hook=stressHook;
#if NET_ENABLED
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
#endif
    setup();
#if NET_ENABLED
    netInit(); scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();} };
#endif
    X.armed=true; X.p1=rl1(); X.p2=rl2();
    unsigned long end=(unsigned long)(hours*3600000.0); while(T<end) loop();
    long nvs = nvsWrites + nvsBool + nvsUChar;
    printf("seed %s, %.1f ora, reset %d: sertes %ld | bekapcs %ld, RL2 %ld, gombnyomas %ld (hosszu %ld), trigger valtas %ld, halozati zavar %ld | hibak %lu, kiesesek %lu, hibavillogas %ld, gyors (hiba miatti) kikapcs %ld | NVS iras %.1f/ora\n",
      argv[2], hours, rr, X.viol, X.ons, X.rl2s, X.presses, X.longPresses, X.trgToggles, X.drops, (unsigned long)st.faults, (unsigned long)st.mainsLoss, X.faultBlinks, X.fastOffs, nvs/hours);
    printf("  hangszorok BE %ld, DC tuske %ld, valodi DC %ld, DC-hiba %ld, tap tuske %ld, valodi tapkieses %ld, tap-hiba %ld, mentett hiba %ld, kezi KI aktiv triggernel %ld\n", X.spkOns, X.dcGlitches, X.dcEvents, X.dcFaults, X.railGlitch, X.railEvents, X.railFaults, X.sevBlocks, X.userOffs);
    return X.viol?1:0; }
  if(sc==75){   // 2026.12.31-i hibajavitasok. argv[2]: S = sutik, H = hosszu beallitasok, M = MQTT, K = tavoli KI hiba alatt, N = halozat nelkuli behuzas hiba alatt, O = feltoltes kozbeni ms-valtas, L = naplosorok, E = esemenynaplo mentese, R = NTC-kesleltetes, G1-G7 = kezi KI / ujraindulas utan nincs onallo bekapcsolas
    char m=argc>2?argv[2][0]:'S'; quiet=!getenv("LOUD"); pins[PIN_BTN]=HIGH; int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    auto vege=[&]{ printf("75%c: %s (%d hiba)\n", m, fails?"BUKOTT":"RENDBEN", fails); return fails; };
    (void)runTo;
    if(m=='R'){   // az RL2 mindig RL2_DELAY_MS-mal az RL1 utan, akkor is, ha a ciklus kozben valt a millis() (NVS-iras, ms-hatar)
      static int n=0; static unsigned long t1=0, t2=0; static int s1=0, s2=0; static unsigned long legkisebb=~0UL; static int be=0;
      hook=[]{ if(rl1()&&!s1){ t1=T; be++; } if(rl2()&&!s2){ t2=T; if(t2-t1<legkisebb) legkisebb=t2-t1; } s1=rl1(); s2=rl2(); };
      rr=ESP_RST_EXT; setTrig(false); setup(); runTo(6000);
      for(int k=1;k<=12;k++){ static int kk; kk=k; n=0; readHook=[]{ if(++n%kk==0){ T++; step(); } };
        setTrig(true); runTo(T+6000); setTrig(false); runTo(T+7000); }
      readHook=nullptr; printf("  %d bekapcsolas, a legrovidebb RL1 -> RL2 ido: %lu ms\n", be, legkisebb);
      ok(be==12 && legkisebb>=RL2_DELAY_MS && legkisebb<RL2_DELAY_MS+60, "RL2 (NTC-athidalas) soha nem huz be RL2_DELAY_MS elott");
      return vege(); }
#if NET_ENABLED
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(false);
    auto indul=[&]{ setup(); netInit(); scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll(); if(mqtt && !mqttUp && routerUp && !qFull) mqttConnect();} }; };
    if(m=='S'){ indul(); runTo(6000);
      httpReq("/login",{{"pw","admin1234"}},"","",HTTP_POST); std::string c=respHdr["Set-Cookie"];
      ok(c.size()>16 && c.rfind("SameSite=Strict")==c.size()-15 && c.find("HttpOnly")!=std::string::npos, "belepes: a suti teljes (HttpOnly, SameSite=Strict a vegen)");
      std::string ck=c.substr(0,c.find(';'));
      httpReq("/",{},"",ck.c_str(),HTTP_GET); c=respHdr["Set-Cookie"];
      ok(lastCode==200 && c.compare(0,ck.size(),ck)==0 && c.rfind("SameSite=Strict")==c.size()-15, "a fooldal ervenyes sutinel megujitja a sutit (a regi, csonka is kijavul)");
      httpReq("/",{},"admin1234","",HTTP_GET); ok(lastCode==200 && respHdr["Set-Cookie"].empty(), "Basic jelszoval nincs suti");
      httpReq("/api/config",{{"web_pass","masikjelszo"}},"",ck.c_str(),HTTP_POST); c=respHdr["Set-Cookie"];
      ok(c.rfind("SameSite=Strict")==c.size()-15 && c.compare(0,ck.size(),ck)!=0, "jelszocsere: uj, teljes suti");
      return vege(); }
    if(m=='H'){ indul(); runTo(6000); std::string hosszu; for(int i=0;i<20;i++) hosszu+="ű";   // 20 karakter, 40 bajt
      httpReq("/api/config",{{"json","1"},{"web_pass",hosszu}},"admin1234"); std::string b=lastBody; runTo(T+3000);
      ok(nvsStr["webPass"]=="admin1234" && b.find("\"web_pass\":false")!=std::string::npos && b.find("\"ok\":false")!=std::string::npos, "32 bajtnal hosszabb weboldal-jelszo: elutasitva, nem zar ki");
      httpReq("/api/status",{},"admin1234","",HTTP_GET); ok(lastCode==200, "a regi jelszo tovabbra is jo");
      httpReq("/api/config",{{"json","1"},{"ssid",hosszu}},"admin1234"); runTo(T+3000); ok(nvsStr["ssid"]=="otthon" && lastBody.find("\"ok\":false")!=std::string::npos, "32 bajtnal hosszabb WiFi nev: elutasitva");
      std::string h70(70,'a'), h100="mqtt://"+std::string(100,'b');
      httpReq("/api/config",{{"json","1"},{"mqtt_uri",h100},{"mqtt_user",hosszu},{"mqtt_pass",h70}},"admin1234"); b=lastBody; runTo(T+3000);
      ok(nvsStr["mqttUri"]=="" && nvsStr["mqttUser"]=="" && nvsStr["mqttPass"]=="" && b.find("\"ok\":false")!=std::string::npos, "tul hosszu MQTT cim / felhasznalo / jelszo: elutasitva");
      httpReq("/api/config",{{"json","1"},{"ssid",hosszu},{"pass","rovid"},{"web_pass",hosszu},{"mqtt_uri",h100},{"mqtt_user",hosszu},{"mqtt_pass",h70},{"ip_mode","fix"},{"ip","300.1.1.1"}},"admin1234");
      ok(lastBody.size()>200 && lastBody.back()=='}' && lastBody.find("nem változott.\"}")!=std::string::npos, "minden hiba egyszerre: a valasz JSON teljes"); printf("    %zu bajt: %s\n", lastBody.size(), lastBody.c_str());
      httpReq("/api/config",{{"ssid",hosszu},{"pass","rovid"},{"web_pass",hosszu},{"mqtt_uri",h100},{"mqtt_user",hosszu},{"mqtt_pass",h70},{"ip_mode","fix"},{"ip","300.1.1.1"}},"admin1234");
      ok(lastBody.rfind("</html>")==lastBody.size()-7, "minden hiba egyszerre: a valaszoldal teljes");
      std::string j32(32,'x'); httpReq("/api/config",{{"json","1"},{"web_pass",j32}},"admin1234"); runTo(T+3000);
      ok(nvsStr["webPass"]==j32 && lastBody.find("\"ok\":true")!=std::string::npos, "pontosan 32 bajt: elfogadva"); httpReq("/api/status",{},j32.c_str(),"",HTTP_GET); ok(lastCode==200, "a 32 bajtos jelszo jo");
      return vege(); }
    if(m=='M'){ pubKeep=true; indul(); runTo(6000);
      auto ment=[&](std::map<std::string,std::string> a){ a["json"]="1"; httpReq("/api/config",a,"admin1234"); std::string b=lastBody; runTo(T+3000); return b; };
      auto vanPub=[&](const char*t,const char*d,size_t tol=0){ for(size_t i=tol;i<pubs.size();i++) if(pubs[i].t==t&&pubs[i].d==d) return (long)i; return -1L; };
      ment({{"mqtt_uri","192.168.1.10"}}); ok(std::string(ncfg.mqttUri)=="mqtt://192.168.1.10" && nvsStr["mqttUri"]=="mqtt://192.168.1.10" && mqttUp, "sema nelkuli cim: mqtt:// elotag, csatlakozik");
      ok(vanPub("erosito/status","online")>=0, "csatlakozaskor online");
      if(!AMP_PROTECTION){ bool mind=true; for(const char*o: {"spk","dc","rail_l","rail_r","temp"}){ std::string t=std::string("homeassistant/binary_sensor/erosito/")+o+"/config"; long i=vanPub(t.c_str(),""); mind&= i>=0 && pubs[i].r==1; } ok(mind, "kikapcsolt vedelem: a bekapcsolt idoszakbol maradt entitasok torolve (ures, megorzott config)"); }
      else ok(vanPub("homeassistant/binary_sensor/erosito/spk/config","")<0, "bekapcsolt vedelem: nincs torlo uzenet");
      pubs.clear(); ment({{"mqtt_off","1"}}); long off=vanPub("erosito/status","offline"), st_=vanPub("STOP",""); ok(off>=0 && st_>off && pubs[off].r==1 && !mqtt, "MQTT kikapcsolasa: elobb offline (megorzott), utana all le");
      mqttStartRc=-1; int i0=mqttInits; ment({{"mqtt_uri","mqtt://192.168.1.10"}}); ok(!mqttUp && !netStarted, "sikertelen kliensinditas: nem marad elindultkent bejegyezve"); mqttStartRc=0; runTo(T+21000); ok(mqttInits>i0+1 && mqttUp, "10 s mulva ujraprobalja, csatlakozik");
      // hosszu MQTT-kieses: a legujabb esemenyek maradnak meg
      { esp_mqtt_event_t ev={}; qFull=true; mqttHandler(nullptr,nullptr,MQTT_EVENT_DISCONNECTED,&ev); for(int i=0;i<40;i++) netEvent("warning","esemeny %d",i); runTo(T+100); pubs.clear(); qFull=false; runTo(T+500);
        auto van=[&](const char*x){ for(auto&p:pubs) if(p.t=="erosito/event"&&p.d.find(x)!=std::string::npos) return true; return false; };
        ok(van("esemeny 39\"") && van("esemeny 24\"") && !van("esemeny 23\""), "MQTT-kieses, 40 esemeny: a legutobbi 16 megmarad (nem a legregebbi)"); }
      // a leghosszabb allapot is elfer az MQTT-pufferben
      { Stats sv=st; float nagy=255.9f; st.onSeconds=4294967295u; st.onCount=st.relayCount=st.mainsLoss=st.faults=st.powerUps=4294967295u; st.optoAvg=nagy/20; st.optoBase=nagy; st.optoBaseN=5; heapFree=heapMin=19999; heapBlock=7999; stackFree=511; rssiV=-128;
        lastFault=F_MAINSOFF; faultActive=true; sevFault=F_RAIL; static char js[4096]; size_t leg=0; for(int f: {F_STUCK,F_CHATTER,F_PRESSES,F_NOMAINS,F_MAINSOFF,F_MAINSLOST,F_DC,F_RAIL,F_TEMP}){ lastFault=f; railFaultMask=2; buildState(js,sizeof js,false); if(strlen(js)>leg) leg=strlen(js); }
        lastFault=F_TEMP; pubs.clear(); netStateDirty=true; netPoll(); bool j=false; for(auto&p:pubs) if(p.t=="erosito/state") j = p.d.size()>300 && p.d.back()=='}';
        printf("  a leghosszabb MQTT allapot: %zu bajt\n", leg); ok(j, "a leghosszabb allapot is teljesen kimegy MQTT-n"); faultActive=false; sevFault=F_NONE; st=sv; }
      return vege(); }
    if(m=='K'){ indul(); runTo(6000);
      setTrig(true); runTo(T+5000); ok(rl1(), "trigger: BE");
      mains=false; runTo(T+200); mains=true; ok(!rl1() && faultActive, "halozatkieses: KI, villog"); remoteOffReq=true; runTo(T+15000); ok(!rl1(), "tavoli KI a villogas alatt: a kieses utan sem kapcsol vissza");
      setTrig(false); runTo(T+500); setTrig(true); runTo(T+3000); ok(rl1(), "a trigger kovetkezo aktiv ele bekapcsol");
      auto rovid=[&]{ for(int i=0;i<3;i++){ setBtn(true); runTo(T+120); setBtn(false); runTo(T+150); } };
      rovid(); runTo(T+2500); ok(!rl1() && lockoutPending, "3 rovid nyomas: hiba, tiltas"); remoteOffReq=true; runTo(T+15000); ok(!rl1(), "tavoli KI a tiltas alatt: utana sem kapcsol be magatol az aktiv triggerre");
      remoteOnReq=true; runTo(T+3000); ok(rl1(), "tavoli BE: ujra BE");
      rovid(); runTo(T+15000); ok(rl1(), "tavoli KI nelkul a tiltas utan tovabbra is visszakapcsol (aktiv trigger)");
      return vege(); }
    if(m=='L'){ nvsStr["mqttUri"]="mqtt://"+std::string(88,'m'); nvsStr["ssid"]=std::string(32,'s'); nvsStr["ip"]="192.168.100.200"; nvsStr["gw"]="192.168.200.201"; indul(); runTo(9000);
      st.relayCount=99999; st.optoAvg=5; heapMin=heapFree=19000; heapBlock=7000; stackFree=500; printStatus(); printHealth(); printHelp(); netStatusLine();
      httpReq("/api/config",{{"json","1"},{"ip_mode","fix"},{"ip","192.168.100.101"},{"gw","192.168.100.1"}},"admin1234"); runTo(T+3000);
      for(int f: {F_DC,F_RAIL,F_TEMP}){ (void)f; } printf("  sortores nelkuli naplosor: %ld%s%s\n", logNoNl, logBad.empty()?"":", az utolso: ", logBad.c_str());
      ok(logNoNl==0, "minden naplosor sortoressel vegzodik (a tul hosszu is)"); return vege(); }
#if OTA_ENABLED
    if(m=='O'){ indul(); runTo(6000); scen=nullptr;   // S3: a feltoltes a masik magon fut, a darab a vezerlo ciklus kozben erkezik, uj ms-ban
      authPass="admin1234"; reqArgs={}; reqMethod=HTTP_POST; curUp.filename="erosito.ino.bin"; curUp.status=UPLOAD_FILE_START; upRoutes["/update"]();
      static int db; db=0; static bool kesz; kesz=false; readHook=[]{ if(kesz) return; T++; step(); if(db<40){ curUp.status=UPLOAD_FILE_WRITE; curUp.currentSize=1436; upRoutes["/update"](); db++; } };
      for(int i=0;i<60;i++) loop(); kesz=true; readHook=nullptr; bool el=!otaBusy;
      curUp.status=UPLOAD_FILE_END; upRoutes["/update"](); lastBody=""; lastCode=0; routes["/update"]();
      ok(!el && lastCode==200, "feltoltes: a ciklus kozben erkezo darab nem szamit elakadasnak"); if(lastCode!=200) printf("    %s\n", lastBody.substr(lastBody.find("<section>")).c_str());
      return vege(); }
#endif
#endif
    if(m=='N'){   // az RL1 halozat nelkul huz be, es kozben bemeneti hiba is jon: a hibavillogas alatt sem maradhat behuzva
      if(!MAINS_CHECK){ ok(true, "halozatfigyeles nelkul nem ertelmezett"); return vege(); }
      rr=ESP_RST_EXT; setTrig(false); setup(); runTo(9000);
      mains=false; runTo(T+200); remoteOnReq=true; while(!rl1() && T<20000) loop(); unsigned long be=T; ok(rl1(), "tavoli BE halozatkieses kozben: RL1 behuz");
      runTo(T+100); startFault(IN_TRIG, F_CHATTER); while(rl1() && T<be+5000) loop();
      printf("       RL1 halozat nelkul %lu ms-ig volt behuzva\n", T-be); ok(T-be<=300, "hibavillogas alatt is 300 ms-on belul elenged");
      mains=true; runTo(T+30000); ok(!faultActive && !lockoutPending && !rl1(), "a hiba lezarul, magatol nem kapcsol be"); return vege(); }
    if(m=='G'){   // kezi KI (gomb / tavoli) vagy KI-kapcsolt ujraindulas utan aktiv trigger mellett: semmilyen automatika nem kapcsol be, csak uj trigger el, gomb vagy tavoli BE
      const char*v=argc>2?argv[2]:"G"; char b=v[1]?v[1]:'1'; bool ujra=b=='5'||b=='6';
      rr = b=='4' ? ESP_RST_POWERON : ujra ? ESP_RST_SW : ESP_RST_EXT;
      if(b=='5'){ rtcOtaMark=OTA_MAGIC; setTrig(true); }                                                             // WiFi-s frissites utani indulas
      if(b=='6'){ rtcMemInfo=1|(1<<8)|0x20000; rtcMemCheck=MEMR_MAGIC^rtcMemInfo; setTrig(true); }   // memoria-or, KI-kapcsolt relenel
#if NET_ENABLED
      indul();
#else
      setTrig(ujra); setup();
#endif
      runTo(6000);
      auto hosszu=[&]{ setBtn(true); runTo(T+900); setBtn(false); runTo(T+300); };
      auto rovid=[&]{ for(int i=0;i<3;i++){ setBtn(true); runTo(T+120); setBtn(false); runTo(T+150); } };
      if(b=='4'){   // aramszunet utani varakozas: gombbal BE, tavoli KI, a varakozas vegen aktiv trigger
        setTrig(true); hosszu(); runTo(T+6000); ok(rl1(), "varakozas alatt gombbal BE"); remoteOffReq=true; runTo(T+4000); ok(!rl1() && powerHold, "tavoli KI a varakozas alatt");
        runTo(T+130000); ok(!powerHold && !rl1(), "a varakozas vegen sem kapcsol vissza az aktiv triggerre");
      } else if(ujra){   // ujraindulas utan KI marad, es egy hiba utani tiltas vege sem kapcsolja be
        runTo(T+9000); ok(!rl1(), "ujraindulas utan, aktiv trigger: KI marad"); rovid(); runTo(T+1000); ok(lockoutPending, "3 rovid nyomas: hiba, tiltas"); runTo(T+15000); ok(!lockoutPending && !rl1(), "a tiltas vegen is KI marad");
      } else if(b=='7' && !TEMP_MONITOR){ ok(true, "hokapcsolo nelkul nem ertelmezett"); return vege();
      } else if(b=='7'){   // tulmelegedes, majd a hules alatt tavoli KI: a hulesi ido vegen sem kapcsol vissza
        setTrig(true); runTo(T+5000); ok(rl1(), "trigger: BE"); tempPin(true); runTo(T+3000); ok(!rl1() && tempHot, "tulmelegedes: KI");
        tempPin(false); runTo(T+30000); ok(tempCooling && !rl1(), "lehult: hulesi ido fut"); remoteOffReq=true; runTo(T+TEMP_COOL_MS+5000); ok(!tempCooling && !rl1(), "a hulesi ido vegen sem kapcsol vissza");
      } else {
        setTrig(true); runTo(T+5000); ok(rl1(), "trigger: BE");
        if(b=='1'){   // harom kiesesnel az automatika szunetel; gombbal BE, majd gombbal KI: a 10 perces sorozat vegen sem kapcsol be
          for(int i=0;i<3;i++){ mains=false; runTo(T+200); mains=true; runTo(T+12000); }
          ok(!rl1() && autoPaused(), "3 kieses: az automatika szunetel"); hosszu(); runTo(T+5000); ok(rl1(), "gombbal BE");
          runTo(T+120000); hosszu(); runTo(T+5000); ok(!rl1(), "gombbal KI"); runTo(T+700000); ok(!autoPaused() && !rl1(), "a kiesessorozat 10 perces nullazasakor sem kapcsol be magatol");
        } else if(b=='2'){   // gombbal KI, utana hiba (3 rovid nyomas) kikapcsolt allapotban: a tiltas vegen sem kapcsol be
          hosszu(); runTo(T+8000); ok(!rl1(), "gombbal KI"); rovid(); runTo(T+15000); ok(!lockoutPending && !rl1(), "hiba a kezi KI utan: a tiltas vegen sem kapcsol be magatol");
        } else {   // tavoli KI, utana hiba
          remoteOffReq=true; runTo(T+8000); ok(!rl1(), "tavoli KI"); rovid(); runTo(T+15000); ok(!lockoutPending && !rl1(), "hiba a tavoli KI utan: a tiltas vegen sem kapcsol be magatol");
        }
      }
      setTrig(false); runTo(T+500); setTrig(true); runTo(T+3000); ok(rl1(), "a trigger kovetkezo aktiv ele bekapcsol");
      return vege(); }
#if LOG_ENABLED
    if(m=='E'){ rr=ESP_RST_EXT; setTrig(false); setup(); runTo(40000); int w0=evWrites;
      netEvent("fault","elso hiba"); ok(evWrites==w0+1, "elso hiba: azonnal mentve"); runTo(T+5000); netEvent("mains_loss","masodik esemeny"); ok(evWrites==w0+1, "5 s mulva ujabb: a flash kimelese miatt meg nem");
      runTo(T+27000); ok(evWrites==w0+2 && evBlob.find("masodik esemeny")!=std::string::npos, "legkesobb 30 s-mal az elozo mentes utan ez is mentve (nem fel ora mulva)");
      int w1=evWrites; runTo(T+600000); ok(evWrites==w1, "utana nincs folosleges iras"); return vege(); }
#endif
    ok(true, "ebben a valtozatban nem ertelmezett"); return vege(); }
  if(sc==74){   // beallitasok mentese (weboldal es app kozos szabalya): ures mezo = marad; open / mqtt_off / ip_mode
    quiet=!getenv("LOUD"); pins[PIN_BTN]=HIGH; int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
#if NET_ENABLED
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri","mqtt://10.0.0.5:1883"},{"mqttUser","ha"},{"mqttPass","mq-titok"},{"webPass","admin1234"},
            {"ip","192.168.1.50"},{"gw","192.168.1.1"},{"mask",""},{"dns",""}};
    rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=10){lp=T; netPoll();} };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    auto js=[&](std::map<std::string,std::string> a, const char*pw="admin1234"){ a["json"]="1"; httpReq("/api/config",a,pw); runTo(T+3000); };
    runTo(6000);
    js({{"ssid",""},{"pass",""},{"mqtt_uri",""},{"mqtt_user",""},{"mqtt_pass",""},{"web_pass",""}});
    ok(lastCode==200 && lastBody.find("\"changed\":false")!=std::string::npos && nvsStr["ssid"]=="otthon" && nvsStr["mqttUri"]=="mqtt://10.0.0.5:1883" && nvsStr["mqttPass"]=="mq-titok" && std::string(ncfg.ip)=="192.168.1.50", "minden mezo ures: semmi nem valtozik (JSON: changed false)");
    js({{"ssid","masik"}});
    ok(nvsStr["ssid"]=="masik" && nvsStr["pass"]=="jelszo123" && lastBody.find("\"wifi\":true")!=std::string::npos, "csak SSID: a WiFi jelszo marad");
    js({{"pass","rovid"}});
    ok(nvsStr["pass"]=="jelszo123" && lastBody.find("8–63")!=std::string::npos, "7 karakternel rovidebb WiFi jelszo: elutasitva, marad");
    js({{"open","1"},{"pass","ezt-figyelmen-kivul"}});
    ok(nvsStr["pass"]=="" && nvsStr["ssid"]=="masik", "Nyilt WiFi: a jelszo torolve");
    js({{"pass","uj-wifi-jelszo"}});
    ok(nvsStr["pass"]=="uj-wifi-jelszo", "uj WiFi jelszo mentve");
    js({{"mqtt_user","masfelh"}});
    ok(nvsStr["mqttUser"]=="masfelh" && nvsStr["mqttUri"]=="mqtt://10.0.0.5:1883" && nvsStr["mqttPass"]=="mq-titok" && lastBody.find("\"wifi\":false")!=std::string::npos && lastBody.find("\"mqtt\":true")!=std::string::npos, "csak MQTT felhasznalo: a cim / jelszo marad, a WiFi nem bont");
    js({{"mqtt_off","1"},{"mqtt_uri","mqtt://x"}});
    ok(nvsStr["mqttUri"]=="" && nvsStr["mqttUser"]=="" && nvsStr["mqttPass"]=="", "MQTT kikapcsolasa: cim, felhasznalo, jelszo torolve");
    js({{"ip_mode","fix"},{"dns","1.1.1.1"}});
    ok(std::string(ncfg.ip)=="192.168.1.50" && std::string(ncfg.dns)=="1.1.1.1" && std::string(ncfg.gw)=="192.168.1.1", "fix IP, csak DNS megadva: az IP / atjaro marad");
    js({{"ip_mode","fix"},{"ip","192.168.1.60"},{"gw","10.0.0.1"}});
    ok(std::string(ncfg.ip)=="192.168.1.50" && lastBody.find("\"ok\":false")!=std::string::npos && lastBody.find("nem változott")!=std::string::npos, "hibas fix IP (mas alhalozat): elutasitva, a regi IP marad");
    js({{"ip_mode","dhcp"}});
    ok(ncfg.ip[0]==0 && std::string(ncfg.gw)=="192.168.1.1" && lastBody.find("\"ip_mode\":\"dhcp\"")!=std::string::npos, "DHCP: a fix IP torolve, az atjaro megorizve");
    js({{"ip_mode","fix"},{"ip","192.168.1.70"}});
    ok(std::string(ncfg.ip)=="192.168.1.70" && std::string(ncfg.gw)=="192.168.1.1", "vissza fix IP-re: csak az IP-t kell megadni");
    js({{"web_pass","rovid"}});
    ok(nvsStr["webPass"]=="admin1234" && lastBody.find("túl rövid")!=std::string::npos, "rovid weboldal-jelszo: elutasitva");
    js({{"web_pass","ujjelszo99"}});
    ok(nvsStr["webPass"]=="ujjelszo99" && lastBody.find("\"web_pass\":true")!=std::string::npos, "uj weboldal-jelszo");
    js({{"ssid","x"}}); ok(lastCode==401, "regi jelszoval: 401");
    js({{"ssid",""}},"ujjelszo99"); ok(lastCode==200, "uj jelszoval: rendben");
    httpReq("/api/config",{{"ssid","web-halo"}},"ujjelszo99"); runTo(T+3000);
    ok(lastCode==200 && lastBody.find("<!DOCTYPE html>")==0 && nvsStr["ssid"]=="web-halo" && nvsStr["pass"]=="uj-wifi-jelszo", "weboldal (HTML valasz): ugyanaz a szabaly");
    httpReq("/api/config",{{"ssid","y"}},"rossz-jelszo"); ok(lastCode==303, "weboldal jelszo nelkul: a belepo oldalra iranyit");
    httpReq("/",{},"ujjelszo99","",HTTP_GET);
    ok(lastBody.find("name=\"open\"")!=std::string::npos && lastBody.find("name=\"mqtt_off\"")!=std::string::npos && lastBody.find("name=\"ip_mode\"")!=std::string::npos, "weboldal: Nyilt WiFi, MQTT kikapcsolasa, IP-mod mezok");
#else
    ok(true, "Home Assistant nelkul nincs halozati beallitas");
#endif
#if NET_ENABLED
    { nvsStr.clear(); netCfgLoad(); httpReq("/api/config",{{"json","1"},{"mqtt_uri","mqtt://10.1.1.1"}},AP_PASS); runTo(T+3000);
      ok(nvsStr.count("mqttUri") && !nvsStr.count("ssid") && !nvsStr.count("pass") && !nvsStr.count("webPass") && !nvsStr.count("ip"),
         "csak MQTT mentve: a secrets.h WiFi / jelszo / IP nem kerul az NVS-be (kesobb a secrets.h modositasa hat)");
      httpReq("/api/config",{{"json","1"},{"ip_mode","fix"},{"ip","192.168.1.88"},{"gw","192.168.1.1"}},AP_PASS); runTo(T+3000);
      ok(nvsStr["ip"]=="192.168.1.88" && !nvsStr.count("ssid"), "csak IP mentve: a WiFi tovabbra is a secrets.h-bol");
      nvsStr.erase("mqttUri"); nvsStr["ssid"]="mentett"; netCfgLoad(); ok(std::string(ncfg.ssid)=="mentett" && std::string(ncfg.pass)==WIFI_PASS && std::string(ncfg.mqttUri)==MQTT_URI, "betoltes kulcsonkent: a mentett SSID, a tobbi a secrets.h-bol"); }
#endif
    printf("74: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==71){   // WiFi-s frissites a weboldalrol (HOME_ASSISTANT). argv[2]: W = weboldal (alap), R = frissites utani indulas, P = regi RTC-jelzo kulso resetnel
    quiet=!getenv("LOUD"); pins[PIN_BTN]=HIGH; int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t)->bool{ try{ while(T<t) loop(); }catch(SimRestart&){ return true; } return false; };
#if OTA_ENABLED && NET_ENABLED
    char m = argc>2 ? argv[2][0] : 'W';
    if(m=='R'){ rtcOtaMark=OTA_MAGIC; rr=ESP_RST_SW; setTrig(true); setup(); runTo(20000);
      ok(!rl1() && rtcOtaMark==0, "frissites utan, aktiv trigger: KI marad, az RTC-jelzo torolve");
      setTrig(false); runTo(21000); setTrig(true); runTo(28000); ok(rl1(), "a trigger kovetkezo aktiv ele bekapcsol");
      printf("71R: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
    if(m=='P'){ rtcOtaMark=OTA_MAGIC; rr=ESP_RST_EXT; setTrig(true); setup(); runTo(8000);
      ok(rl1(), "kulso reset regi RTC-jelzovel: normal indulas (aktiv triggerre BE)");
      printf("71P: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    rr=ESP_RST_EXT; setTrig(false); setup(); netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=100){lp=T; netPoll();} };
    auto press=[&]{ setBtn(true); runTo(T+700); setBtn(false); runTo(T+3500); };
    runTo(6000);
    httpReq("/",{},"admin1234","",HTTP_GET);
    ok(lastCode==200 && lastBody.find("action=\"/update\"")!=std::string::npos && lastBody.find(FW_VERSION)!=std::string::npos, "weboldal: frissito urlap es verzio"); dumpPage("page_main.html");
    { NetCfg sv=ncfg; memset(ncfg.ssid,'"',32); ncfg.ssid[32]=0; memset(ncfg.mqttUri,'"',95); ncfg.mqttUri[95]=0; memset(ncfg.mqttUser,'"',32); ncfg.mqttUser[32]=0;
      for(char*f: {ncfg.ip,ncfg.gw,ncfg.mask,ncfg.dns}) strcpy(f,"255.255.255.255");
      st.onSeconds=4000000000UL; lastFault=F_TEMP; faultActive=true; sevFault=F_RAIL; static char js[2048]; buildState(js,sizeof js,true); size_t L=strlen(js);
      faultActive=false; sevFault=F_NONE; ncfg=sv; printf("  leghosszabb allapot-JSON: %zu bajt\n", L);
      ok(L>100 && L<1900 && js[L-1]=='}', "a leghosszabb allapot-JSON is elfer (2048)"); }
    press(); ok(rl1(), "gombbal BE");
    httpUpload("/update","admin1234",10); ok(lastCode==400 && lastBody.find("be van kapcsolva")!=std::string::npos && !otaBusy && updBytes==0, "bekapcsolt erositonel: elutasitva, nem ir a flashre"); dumpPage("page_ota_fail.html");
    press(); runTo(T+6000); ok(!rl1(), "gombbal KI");
    int e0=updEnds; httpUpload("/update","rossz",10); ok(lastCode==400 && lastBody.find("bejelentkez")!=std::string::npos && updEnds==e0 && !otaBusy, "jelszo nelkul: elutasitva");
    otaPart=false; httpUpload("/update","admin1234",10); ok(lastCode==400 && lastBody.find("OTA programter")!=std::string::npos && !otaBusy, "OTA-terulet nelkul (rossz particios tabla): elutasitva"); otaPart=true;
    updEndOk=false; httpUpload("/update","admin1234",10); ok(lastCode==400 && lastBody.find("hibás fájl")!=std::string::npos && !otaBusy && !otaRestartReq, "hibas kepfajl: elutasitva, a regi program fut"); updEndOk=true;
    int a0=updAborts; httpUpload("/update","admin1234",10,3); ok(lastCode==400 && lastBody.find("megszakadt")!=std::string::npos && !otaBusy && updAborts>a0, "megszakadt feltoltes: abort, tiltas feloldva");
    authPass="admin1234"; curUp.status=UPLOAD_FILE_START; upRoutes["/update"](); curUp.status=UPLOAD_FILE_WRITE; curUp.currentSize=1436; upRoutes["/update"]();
    ok(otaBusy && updRunning, "elakado feltoltes: fut");
    setBtn(true); runTo(T+700); setBtn(false); runTo(T+6000); ok(!rl1(), "feltoltes kozben a gomb sem kapcsol be");
    runTo(T+125000); ok(!otaBusy, "2 perc adat nelkul: a bekapcsolasi tiltas feloldva");
    a0=updAborts; httpUpload("/update","admin1234",20); ok(lastCode==200 && updAborts>a0 && otaRestartReq, "ujabb feltoltes az elakadt utan: a maradekot eldobja, sikeres");
    ok(lastBody.find("refresh")!=std::string::npos, "valaszoldal: 20 s mulva frissul"); dumpPage("page_ota_ok.html");
    httpReq("/api/power",{{"state","on"}},"admin1234"); ok(lastCode==409 && lastBody.find("frissítés")!=std::string::npos, "frissites utan: az app BE kerese 409");
    setTrig(true); remoteOnReq=true; bool r=runTo(T+1000); ok(!r && !rl1(), "ujraindulasig sem trigger, sem tavoli parancs nem kapcsol be");
    r=runTo(T+3000); ok(r && rtcOtaMark==OTA_MAGIC && !rl1(), "1,5 s mulva szabalyos ujraindulas, relek KI, RTC-jelzo beallitva");
#else
    (void)runTo; ok(true, "nincs WiFi-s frissites a weboldalon ebben a valtozatban");
#endif
    printf("71: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==72){   // szerviz-AP (HOME_ASSISTANT nelkul): 5-8 s gomb, eseménynaplo, frissites, idokorlatok
    quiet=!getenv("LOUD"); pins[PIN_BTN]=HIGH; int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t)->bool{ try{ while(T<t) loop(); }catch(SimRestart&){ return true; } return false; };
#if SERVICE_AP
    rr=ESP_RST_EXT; setTrig(false); setup(); runTo(6000);
#if LOG_ENABLED
    ok(bootNo==1 && evlog.count>=1 && strstr(evlog.e[0].text,"Indulás"), "esemenynaplo: inditas bejegyzes, 1. inditas");
    netEvent("warning", "<b>x&y</b>");
    netEvent("warning", "%s", "ékezet: őőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőőő");
    { const char *t=evlog.e[(evlog.head+EVLOG_N-1)%EVLOG_N].text; size_t n=strlen(t); ok(n<56 && (uint8_t)t[n-1]!=0xC5, "levagott ekezetes szoveg: nincs felbevagott UTF-8 karakter"); }
    { int w0=evWrites; netEvent("fault","Gomb: ismetlodo"); uint16_t c1=evlog.count; int w1=evWrites; netEvent("fault","Gomb: ismetlodo"); netEvent("fault","Gomb: ismetlodo");
      ok(evlog.count==c1 && evlog.e[(evlog.head+EVLOG_N-1)%EVLOG_N].rep==2 && evWrites==w1 && w1>w0, "ismetlodo esemeny: osszevonva (x3), csak az elso irja azonnal a flash-t"); }
#endif
    auto press=[&]{ setBtn(true); runTo(T+700); setBtn(false); runTo(T+3500); };
    press(); ok(rl1(), "gombbal BE"); press(); runTo(T+6000); ok(!rl1(), "gombbal KI");
    auto svcRun=[&]()->bool{ bool rs=false; ok(svcFn!=nullptr, "a szerviz-AP task elindult"); inSvc=true; try{ svcFn(nullptr); }catch(SimRestart&){ rs=true; } inSvc=false; svcFn=nullptr; return rs; };
    setBtn(true); runTo(T+6000); setBtn(false); runTo(T+100);
    ok(svcRunning && !rl1(), "5-8 s gombnyomas: szerviz-AP indul, a rele KI marad");
    static unsigned long t0; static int c401, c200, c302, cOn; static std::string page, loc, onBody;
    t0=T; apClients=1;
    scen=[]{ unsigned long d=T-t0;
      if(d==1000){ httpReq("/",{},"rossz","",HTTP_GET); c401=lastCode; }
      if(d==2000){ httpReq("/",{},AP_PASS,"",HTTP_GET); c200=lastCode; page=lastBody; }
      if(d==3000){ httpReq("/hotspot-detect.html",{},"","",HTTP_GET); c302=lastCode; loc=respHdr["Location"]; }
      if(d==4000) setTrig(true);
      if(d==12000){ httpUpload("/update",AP_PASS,10); cOn=lastCode; onBody=lastBody; }
      if(d==13000) setTrig(false);
      if(d==25000) apClients=0; };
    bool rs=svcRun(); unsigned long dur=T-t0;
    ok(!rs && !svcRunning && apUp==false, "a szerviz-AP leallt, a WiFi KI");
    ok(dur>=25000+300000-10 && dur<25000+300000+2000, "kliens nelkul 5 perc utan leall");
    ok(c401==401, "rossz jelszo: 401"); lastBody=page; dumpPage("page_svc.html"); ok(c200==200, "admin / AP_PASS: oldal");
    ok(c302==302 && loc=="http://192.168.4.1/", "captive portal: minden cim a szerviz-oldalra");
    ok(page.find(FW_VERSION)!=std::string::npos && page.find("Firmware")!=std::string::npos, "oldal: firmware verzio");
#if LOG_ENABLED
    { size_t pi=page.find("Indulás: "), pb=page.find("Bekapcsolás ("), pk=page.find("Kikapcsolás (");
      ok(page.find("Eseménynapló")!=std::string::npos && pi!=std::string::npos && pb!=std::string::npos && pk!=std::string::npos && pk<pb && pb<pi, "esemenynaplo: legujabb elol");
      ok(page.find("&lt;b&gt;x&amp;y&lt;/b&gt;")!=std::string::npos && page.find("<b>x")==std::string::npos, "esemenynaplo: HTML-escape"); }
#else
    ok(page.find("Eseménynapló")==std::string::npos, "EVENT_LOG false: nincs esemenynaplo");
#endif
#if OTA_ENABLED
    ok(page.find("action=\"/update\"")!=std::string::npos, "oldal: frissito urlap");
    ok(cOn==400 && onBody.find("be van kapcsolva")!=std::string::npos, "szerviz-AP alatt a trigger bekapcsolt; frissites ilyenkor elutasitva");
#else
    ok(page.find("/update")==std::string::npos, "WIFI_OTA false: nincs frissito urlap");
#endif
#if LOG_ENABLED
    { EvLog sv=evlog; for(int i=0;i<EVLOG_N+3;i++){ char b[80]; memset(b,'&',70); b[70]=0; b[0]='0'+i%10; netEvent("warning","%s",b); }
      netEvent("warning","%s","utolso"); netEvent("warning","%s","utolso");
      httpReq("/",{},AP_PASS,"",HTTP_GET); dumpPage("page_svc_full.html"); printf("  teli naplo: oldal %zu bajt\n", lastBody.size());
      ok(evlog.count==EVLOG_N && lastBody.size()>8000 && lastBody.size()<13900 && lastBody.rfind("</html>")==lastBody.size()-7, "teli naplo (24 bejegyzes, escape-pel): a teljes oldal elfer");
      ok(lastBody.find("utolso <span class=\"dim\">(×2")!=std::string::npos, "osszevont bejegyzes: (×2) jelolve"); evlog=sv; }
#endif
    runTo(T+6000);
    setBtn(true); runTo(T+6000); setBtn(false); runTo(T+100); ok(svcRunning, "ujra 5-8 s: ujra indul");
    t0=T; apClients=1; scen=nullptr; rs=svcRun(); dur=T-t0;
    ok(!rs && !svcRunning && dur>=900000-10 && dur<902000, "klienssel is legfeljebb 15 percig fut");
#if OTA_ENABLED
    setBtn(true); runTo(T+6000); setBtn(false); runTo(T+100);
    t0=T; apClients=1;
    scen=[]{ if(T-t0==1500) netEvent("fault","teszt hiba (friss mentes)"); if(T-t0==2000){ httpUpload("/update",AP_PASS,30); c200=lastCode; } };
#if LOG_ENABLED
    int w0=evWrites; uint16_t cnt0=0;
#endif
    rs=svcRun();
    ok(rs && c200==200 && rtcOtaMark==OTA_MAGIC && !rl1(), "frissites a szerviz-AP-n: sikeres, szabalyos ujraindulas");
#if LOG_ENABLED
    ok(evWrites>w0, "ujraindulas elott a naplo mentve");
    cnt0=evlog.count; memset(&evlog,0,sizeof evlog); evlogLoad();
    ok(bootNo==2 && evlog.count==cnt0 && strstr(evlog.e[(evlog.head+EVLOG_N-1)%EVLOG_N].text,"Firmware-frissítés"), "ujrainditas utan: naplo visszatoltve, 2. inditas");
#endif
#endif
    svcRunning=false;   // a szimulációban az újraindulás kivétel: a task nem futott végig
    svcCreateFail=true; runTo(T+10000); setBtn(true); runTo(T+6000); setBtn(false); runTo(T+100); ok(!svcRunning, "kevés memoria (task nem indithato): nem ragad be"); svcCreateFail=false;
#else
    (void)runTo; setTrig(false); rr=ESP_RST_EXT; setup(); runTo(5000); setBtn(true); runTo(T+6000); setBtn(false); runTo(T+100);
    ok(svcFn==nullptr, "szerviz-AP nelkul (vagy HOME_ASSISTANT mellett): 5-8 s nem indit szerviz-AP-t");
#endif
    printf("72: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==73){   // hutoborda hokapcsolo (AMP_PROTECTION). argv[2]: B = meleg hutobordaval indul
    quiet=!getenv("LOUD"); pins[PIN_BTN]=HIGH; int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    auto press=[&]{ setBtn(true); runTo(T+700); setBtn(false); runTo(T+3500); };
#if AMP_PROTECTION
    if(argc>2 && argv[2][0]=='B'){ tempPin(true); rr=ESP_RST_EXT; setTrig(true); setup(); runTo(10000);
      ok(!rl1() && tempHot, "meleg hutobordaval indul: aktiv triggerre sem kapcsol be"); press(); ok(!rl1(), "gombbal sem");
      tempPin(false); runTo(T+2000); ok(tempCooling && !rl1(), "kihult a kapcsolo: hulesi ido");
      press(); ok(rl1(), "hules alatt gombbal bekapcsolhato");
      if(TEMP_SWITCH_NC){ pins[D8]=HIGH; runTo(T+1500); ok(!rl1() && lastFault==F_TEMP, "NC: szakadt hokapcsolo-vezetek (HIGH) = tulmelegedes, KI"); }
      printf("73B: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
    rr=ESP_RST_EXT; setTrig(true); setup();
#if NET_ENABLED
    netInit();
#endif
    runTo(8000); ok(rl1() && spk(), "aktiv triggerre BE");
    tempPin(true); runTo(T+800); tempPin(false); runTo(T+2000); ok(rl1() && spk() && !faultActive && !tempHot, "0,8 s zaras: nincs hatasa (1 s szures)");
    tempPin(true); unsigned long tz=T, toff=0; while(T<tz+1200){ loop(); if(!rl1() && !toff) toff=T; }
    ok(toff && toff-tz>=1000 && toff-tz<=1010 && !spk() && lastFault==F_TEMP && tempHot, "tartos zaras: 1 s utan hangszorok es relek KI");
    ok(sevFault==F_NONE && faultStreak==0 && !trigOff, "nem sulyos hiba: nem mentett, nem hibasorozat, trigger figyeles marad");
#if NET_ENABLED
    { char js[1800]; buildState(js,sizeof js,true); ok(strstr(js,"\"temp\":\"ON\"")!=nullptr, "allapot JSON: temp ON"); }
#endif
    runTo(T+30000); press(); ok(!rl1(), "melegen gombbal sem kapcsol be");
#if NET_ENABLED
    remoteOnReq=true; runTo(T+3000); ok(!rl1(), "melegen tavolrol sem");
    nvsStr["webPass"]="admin1234"; ncfg.webPass[0]=0; strcpy(ncfg.webPass,"admin1234");
    httpReq("/api/power",{{"state","on"}},"admin1234"); ok(lastCode==409 && lastBody.find("hűtőborda")!=std::string::npos, "melegen az app BE kerese: 409 + indok");
#endif
    tempPin(false); unsigned long topen=T; runTo(T+1500); ok(!tempHot && tempCooling, "nyitott: 10 perc hulesi ido");
#if NET_ENABLED
    { char js[1800]; buildState(js,sizeof js,true); ok(strstr(js,"\"temp\":\"OFF\"") && !strstr(js,"\"temp_cool_s\":0,"), "allapot JSON: temp OFF, hulesi ido > 0"); }
#endif
    setTrig(false); runTo(T+500); setTrig(true); runTo(T+60000); ok(!rl1(), "hules alatt aktiv trigger (uj el is): nem kapcsol be");
    runTo(topen+1000+600000+3000); ok(rl1() && !tempCooling, "10 perc hules utan aktiv triggerre visszakapcsol");
    tempPin(true); runTo(T+1500); ok(!rl1(), "ujra tulmelegedes: KI"); tempPin(false); runTo(T+30000);
    press(); ok(rl1(), "hules alatt gombbal bekapcsolhato (kezi)");
    press(); runTo(T+700000); ok(!rl1(), "gombbal kikapcsolva: a hules vege utan sem kapcsol vissza magatol");
#else
    (void)press; rr=ESP_RST_EXT; setTrig(true); setup(); runTo(8000); pins[D8]=LOW; runTo(T+5000);
    ok(rl1() && !tempHot && PIN_TEMP==-1, "AMP_PROTECTION false: nincs homersekletfigyeles"); pins[D8]=HIGH;
#endif
    printf("73: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==70){   // labkiosztas: AMP_PROTECTION be / ki
    quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; setTrig(false); int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    setup();
#if NET_ENABLED
    netInit(); scen=[]{ static unsigned long lp=0; if(T-lp>=50){lp=T; netPoll();} };
#endif
    runTo(6000);
    if(AMP_PROTECTION) ok(PIN_BTN==D9 && PIN_RAIL_L==D2 && PIN_RAIL_R==D6 && PIN_SPK==D7 && PIN_DC==D0 && PIN_TEMP==D8, "uj labkiosztas: gomb D9, tap D2 / D6, hangszoro D7, DC D0, hokapcsolo D8");
    else ok(PIN_BTN==D2 && !SPEAKER_PROTECT && !RAIL_MONITOR, "regi labkiosztas: gomb D2, vedelem nelkul");
    ok(PIN_LED==D1 && PIN_TRIG==D3 && PIN_FB1==D4 && PIN_RL2==D5 && PIN_RL1==D10, "kozos labak: LED D1, trigger D3, optó D4, RL2 D5, RL1 D10");
    setBtn(true); runTo(T+700); setBtn(false); runTo(T+3500);
    ok(rl1() && rl2(), "gombbal bekapcsol (a kivalasztott gomblabon)");
    if(AMP_PROTECTION) ok(pins[D7]==HIGH, "hangszorok BE (D7)");
    else {
      ok(pinWrites[D0]==0 && pinWrites[D6]==0 && pinWrites[D7]==0 && pinWrites[D8]==0 && pinWrites[D9]==0, "a D0, D6-D9 labakat a program nem irja");
      pins[D0]=LOW; pins[D8]=LOW; pins[D6]=LOW; runTo(T+5000); ok(rl1() && !faultActive && sevFault==F_NONE, "D0 / D8 / D6 LOW: nincs hatasa (nincs DC- / tap- / homersekletfigyeles)"); pins[D0]=HIGH; pins[D8]=HIGH; pins[D6]=HIGH;
#if NET_ENABLED
      { char js[1700]; buildState(js,sizeof js,true); ok(strstr(js,"\"spk\":\"\"")&&strstr(js,"\"rail_l\":\"\""), "allapot: hangszoro / tap mezok uresek"); }
#endif
    }
    setBtn(true); runTo(T+700); setBtn(false); runTo(T+3000); ok(!rl1(), "gombbal kikapcsol");
    ok(badPin==0, "nincs ervenytelen labra iras / olvasas");
    printf("70: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==69){   // gomb: be / ki elengedeskor; 5-8 s nyomas = halozati beallitasok torlese
    quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; setTrig(false); int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
#if NET_ENABLED
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri","mqtt://x"},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
#endif
    setup();
#if NET_ENABLED
    netInit();
    scen=[]{ static unsigned long lp=0; if(T-lp>=50){lp=T; netPoll();} };
#endif
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    runTo(8000);
#if NET_ENABLED
    ok(nvsStr.count("ssid") && strcmp(ncfg.webPass,"admin1234")==0, "kiindulas: mentett WiFi / weboldal-jelszo");
#endif
    unsigned long t0=T; setBtn(true); runTo(t0+3000); ok(!rl1(), "3 s nyomva: meg nincs bekapcsolas (elengedeskor dont)");
    setBtn(false); runTo(T+100); ok(rl1(), "3 s utan elengedve: BE");
    runTo(T+5000);
    setBtn(true); runTo(T+5500); ok(rl1(), "5,5 s nyomva: a relek nem valtoztak");
    int fl=0, pv=pins[D1]; for(unsigned long e=T+1000; T<e;){ loop(); int l=pins[D1]; if(l&&!pv) fl++; pv=l; }
    ok(fl>=6 && btnResetWindow, "5-8 s kozott a LED gyorsan villog (most kell elengedni)");
    setBtn(false); runTo(T+500);
#if NET_ENABLED
    ok(rl1() && !nvsStr.count("ssid") && strcmp(ncfg.webPass, AP_PASS)==0, "6,5 s utan elengedve: halozati beallitasok torolve, a relek BE maradtak");
#else
    ok(rl1(), "6,5 s utan elengedve (HA nelkul): nincs teendo, a relek BE maradtak");
#endif
    setBtn(true); runTo(T+9000); setBtn(false); runTo(T+500); ok(rl1() && !faultActive, "9 s nyomas: nincs teendo (nincs be / ki, nincs hiba)");
    setBtn(true); runTo(T+4900); setBtn(false); runTo(T+3000); ok(!rl1(), "4,9 s utan elengedve: KI");
    setBtn(true); runTo(T+11000); ok(faultActive || lockoutPending, "11 s nyomva: beragadt gomb hiba"); setBtn(false); runTo(T+20000);
    ok(!rl1(), "beragadt gomb utan elengedve: nincs bekapcsolas");
    printf("69: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==67){   // DC / tap hiba: mentes, trigger KI, csak fizikai gomb; ujrainditas utan is
    quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; setTrig(true); int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    auto press=[&](){ setBtn(true); runTo(T+600); setBtn(false); };
    if(argc>2 && argv[2][0]=='H'){   // aramszunet utan, mentett hibaval: a tavoli BE nem fogyasztja el a gomb lehetoseget; LED
      nvsNum["sev"]=F_RAIL; nvsNum["trigOff"]=1; rr=ESP_RST_POWERON; setup(); runTo(10000);
      int fl=0, pv=0; for(unsigned long e=T+3000; T<e;){ loop(); int l=pins[D1]; if(l&&!pv) fl++; pv=l; }
      ok(powerHold && fl==3, "varakozas + mentett hiba: a LED 3 s alatt harmat villan");
      remoteOnReq=true; runTo(T+7000); ok(!rl1() && !holdBtnUsed, "tavoli BE a varakozas alatt: tiltva, nem fogyasztja el a gomb lehetoseget");
      press(); runTo(T+3000); ok(rl1() && sevFault==F_NONE && powerHold, "fizikai gomb a varakozas alatt: BE, nyugtazva");
      printf("67H: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
    if(argc>2 && argv[2][0]=='R'){   // "ujraindulas": a mentett hiba es a trigger tiltas megmarad
      nvsNum["sev"]=F_DC; nvsNum["sevCnt"]=1; nvsNum["trigOff"]=1; setup(); runTo(15000);
      ok(sevFault==F_DC && trigOff && !rl1(), "ujraindulas utan: mentett DC hiba, trigger KI, nem kapcsol be");
      remoteOnReq=true; runTo(T+7000); ok(!rl1(), "tavoli BE tiltva");
      press(); runTo(T+3000); ok(rl1() && sevFault==F_NONE && nvsNum["sev"]==F_NONE, "fizikai gomb: BE, a mentett hiba torolve");
      printf("67R: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
    setup();
#if NET_ENABLED
    netInit();
#endif
    runTo(8000); ok(rl1() && spk(), "bekapcsolva aktiv triggerre");
    pins[D0]=LOW; runTo(T+100); pins[D0]=HIGH;
    ok(!rl1() && sevFault==F_DC && nvsNum["sev"]==F_DC && trigOff && nvsNum["trigOff"]==1, "DC hiba: KI, mentve, trigger figyeles KI (mentve)");
    runTo(T+20000); setTrig(false); runTo(T+500); setTrig(true); runTo(T+8000); ok(!rl1(), "aktiv trigger, uj trigger el: nem kapcsol be");
    remoteOnReq=true; runTo(T+7000); ok(!rl1(), "tavoli (app / HA) BE: tiltva");
#if NET_ENABLED
    httpReq("/api/power",{{"state","on"}},ncfg.webPass); ok(lastCode==409, "weboldal / app BE: HTTP 409 (csak gombbal)");
    { char js[1700]; buildState(js,sizeof js,true); ok(strstr(js,"\"latched\":\"DC hiba")!=nullptr && strstr(js,"\"problem\":\"ON\""), "allapot: latched + problem"); }
#endif
    remoteTrigReq=1; runTo(T+200); ok(!trigOff && sevFault==F_DC, "trigger figyeles kezzel visszakapcsolhato, a mentett hiba marad");
    setTrig(false); runTo(T+500); setTrig(true); runTo(T+8000); ok(!rl1(), "visszakapcsolt trigger mellett sem kapcsol be gomb nelkul");
    press(); runTo(T+3000); ok(rl1() && spk() && sevFault==F_NONE, "fizikai gomb: BE, nyugtazva");
    setTrig(false); runTo(T+3000); ok(!rl1(), "nyugtazas utan a trigger ujra mukodik (KI)");
    setTrig(true); runTo(T+8000); ok(rl1(), "nyugtazas utan a trigger ujra mukodik (BE)");
    railFail[1]=true; runTo(T+200); railFail[1]=false;
    ok(!rl1() && sevFault==F_RAIL && trigOff && sevCount==2, "tap hiba: KI, mentve, trigger figyeles ujra KI");
    runTo(T+20000); setTrig(false); runTo(T+500); setTrig(true); runTo(T+8000); ok(!rl1(), "tap hiba utan sem kapcsol be triggerre");
    printf("67: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==66){   // erosito-tapfigyeles
    quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; setTrig(true); setup(); int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    auto press=[&](){ setBtn(true); runTo(T+600); setBtn(false); };
    runTo(8000); ok(rl1() && rl2() && spk() && rails[0].ok && rails[1].ok, "bekapcsolas: mindket tap OK, hangszorok BE");
    railFail[0]=true; runTo(T+40); railFail[0]=false; runTo(T+500); ok(spk() && !faultActive, "40 ms-os taptuske (bal): nincs hiba");
    unsigned long t0=T, tOff=0; railFail[0]=true; while(T<t0+200){ loop(); if(!spk()&&!tOff) tOff=T; }
    ok(tOff && tOff-t0>=50 && tOff-t0<=52, "bal tap kiesik: hangszorok 50-52 ms alatt KI");
    ok(!rl1() && !rl2() && lastFault==F_RAIL && railFaultMask==1, "relek KI, hiba: bal erosito");
    railFail[0]=false; runTo(T+20000); ok(!rl1(), "tiltas utan aktiv triggerre sem kapcsol be magatol");
    press(); runTo(T+3000); ok(rl1() && spk(), "hosszu gombnyomas: ujra BE");
    press(); runTo(T+8000);
    railFail[1]=true; press(); runTo(T+2500); ok(rl1() && rl2() && !spk(), "jobb tap nincs bekapcsolaskor: RL2 igen, hangszorok varnak");
    runTo(T+1500); ok(!rl1() && lastFault==F_RAIL && railFaultMask==2, "1 s varakozas utan hiba: jobb erosito, minden KI");
    railFail[1]=false; runTo(T+12000);
    railFail[1]=true; press(); runTo(T+2400); railFail[1]=false; runTo(T+200); ok(rl1() && spk(), "a tap a varakozas alatt megjon: hangszorok BE");
    printf("66: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==65){   // hangszorovedo
    quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; setTrig(true); setup(); int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    unsigned long tRl2=0, tSpk=0; while(T<20000){ loop(); if(rl2()&&!tRl2) tRl2=T; if(spk()&&!tSpk) tSpk=T; }
    ok(tRl2 && tSpk && tSpk-tRl2>=1000 && tSpk-tRl2<=1002, "hangszorok az RL2 utan 1 s-mal");
    pins[D0]=LOW; runTo(T+15); pins[D0]=HIGH; runTo(T+500); ok(spk() && rl1() && !faultActive, "15 ms-os DC-tuske: nincs hiba");
    unsigned long t0=T; pins[D0]=LOW; unsigned long tOff=0; while(T<t0+100){ loop(); if(!spk()&&!tOff) tOff=T; }
    ok(tOff && tOff-t0>=20 && tOff-t0<=22, "valodi DC: hangszorok 20-22 ms alatt KI");
    ok(!rl1() && !rl2(), "valodi DC: RL1 / RL2 is KI");
    pins[D0]=HIGH; runTo(T+30000); ok(!rl1(), "tiltas utan aktiv triggerre sem kapcsol be (csak gomb / tavoli)");
    setBtn(true); runTo(T+600); setBtn(false); runTo(T+3000); ok(rl1() && spk(), "hosszu gombnyomas: ujra BE, hangszorok is");
    setBtn(true); runTo(T+600); setBtn(false); runTo(T+8000);
    pins[D0]=LOW; setBtn(true); runTo(T+600); setBtn(false); runTo(T+2500); ok(rl1() && rl2() && !spk(), "bekapcsolaskor DC: RL2 igen, hangszorok varnak");
    pins[D0]=HIGH; runTo(T+50); ok(spk(), "a DC megszunt a varakozasban: hangszorok BE");
    setBtn(true); runTo(T+600); setBtn(false); runTo(T+8000);
    pins[D0]=LOW; setBtn(true); runTo(T+600); setBtn(false); unsigned long ts=T; runTo(T+6000);
    ok(!rl1() && !spk() && st.faults>=2, "tartos DC bekapcsolaskor: 2 s varakozas utan hiba, minden KI");
    pins[D0]=HIGH; runTo(T+12000); (void)ts;   // 2. hiba: a tiltas 10 s (duplazodik)
    setBtn(true); runTo(T+600); setBtn(false); runTo(T+3000); ok(spk(), "ismet BE");
    remoteTrigReq=1; runTo(T+100); ok(!trigOff, "trigger figyeles kezzel visszakapcsolva");
    unsigned long t1=T; setTrig(false); unsigned long tS=0, tR=0; while(T<t1+5000){ loop(); if(!spk()&&!tS) tS=T; if(!rl1()&&!tR) tR=T; }
    ok(tS && tR && tS<=tR, "kikapcsolas: hangszorok elsokent (vagy egyutt) valnak le");
    setTrig(true); runTo(T+8000); ok(spk(), "trigger ujra: BE");
    mains=false; unsigned long t2=T; tS=0; while(T<t2+100){ loop(); if(!spk()&&!tS) tS=T; } mains=true;
    ok(tS && tS-t2<=26, "halozatkieses: hangszorok 26 ms-on belul KI");
    printf("65: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==64){   // memoria-or. argv[2]: A=kritikus, B=veszhelyzet, C=ujraindulas utan, D=hurok-vedelem, E=rovid kilenges
    char m=argv[2][0]; quiet=!getenv("LOUD"); pins[PIN_BTN]=HIGH; int fails=0;
    auto ok=[&](bool c,const char*t){ printf("  %s %s\n", c?"OK  ":"HIBA", t); if(!c) fails++; };
    auto runTo=[&](unsigned long t)->bool{ try{ while(T<t) loop(); }catch(SimRestart&){ return true; } return false; };
#if NET_ENABLED
    nvsStr={{"ssid","otthon"},{"pass","jelszo123"},{"mqttUri",""},{"mqttUser",""},{"mqttPass",""},{"webPass","admin1234"}};
    scen=[]{ static unsigned long lp=0; if(T-lp>=100){lp=T; netPoll();} };
#endif
    if(m=='F'){ rtcMemInfo = 1 | (1<<8) | 0x20000; rtcMemCheck = MEMR_MAGIC ^ rtcMemInfo; rr=ESP_RST_SW; setTrig(true); setup();
      runTo(20000); ok(!rl1(), "KI-kapcsolt relenel tortent ujrainditas, aktiv trigger: KI marad");
      setTrig(false); runTo(21000); setTrig(true); runTo(28000); ok(rl1(), "a trigger kovetkezo aktiv ele bekapcsol");
      printf("64%c: %s\n", m, fails?"BUKOTT":"RENDBEN"); return fails; }
    if(m=='C'){ rtcMemInfo = 1 | (2<<8) | 0x10000 | 0x20000; rtcMemCheck = MEMR_MAGIC ^ rtcMemInfo; rr=ESP_RST_SW; setTrig(false); setup();
      bool r=runTo(3000); ok(!r && !rl1(), "ujraindulas utan 3 s: meg KI (minimalis kikapcsolt ido)");
      runTo(7000); ok(rl1(), "5 s utan visszakapcsolt (relek BE voltak)"); ok((memInfo&0x30000)==0 && (memInfo&0xFF)==1, "RTC: jelzobitek torolve, szamlalo 1");
      runTo(7000+3600000UL+2000); ok((memInfo&0xFF)==0, "1 ora zavartalan futas utan a szamlalo 0");
      printf("64%c: %s\n", m, fails?"BUKOTT":"RENDBEN"); return fails; }
    rr=ESP_RST_EXT; setTrig(true); if(m=='D'){ rtcMemInfo=3; rtcMemCheck=MEMR_MAGIC^3; } setup();
    if(!runTo(8000)) ok(rl1()&&rl2(), "bekapcsolva aktiv triggerre");
    if(m=='A'){
      heapFree=11000; bool r=runTo(8000+29000); ok(!r && rl1(), "kritikus 29 s: meg nincs teendo, relek BE");
      long d0=discCount; r=runTo(8000+33000);
#if NET_ENABLED
      ok(!r && rl1() && discCount>d0, "30 s utan: halozat ujraindul, relek BE maradnak");
      r=runTo(8000+33000+59000); ok(!r && rl1(), "halozat-ujrainditas utan 60 s varakozas");
      r=runTo(8000+33000+65000); ok(!r && rl1(), "nem javult, de a relek BE: nincs ujrainditas, var");
#else
      ok(!r || true, "(HA nelkul nincs halozat-lepes)");
      r=runTo(8000+40000); ok(!r && rl1(), "relek BE: nincs ujrainditas, var");
#endif
      setTrig(false); unsigned long t0=T; r=runTo(T+20000);
      ok(r, "trigger KI -> relek KI -> szabalyos ujrainditas");
      ok(!rl1() && !rl2(), "ujrainditaskor a relek KI");
      ok(T-t0 >= 30 && T-t0 < 6000, "ujrainditas a kikapcsolas utan rogton");
      ok((rtcMemInfo&0xFF)==1 && ((rtcMemInfo>>8)&0xFF)==1 && !(rtcMemInfo&0x10000) && (rtcMemInfo&0x20000), "RTC: 1. ujrainditas, ok: keves memoria, relek KI voltak");
    }
    if(m=='B'){
      heapBlock=1500; unsigned long t0=T; int p1=1,p2=1; bool r=false; unsigned long tr=0;
      try{ while(T<t0+10000){ loop(); p1=rl1(); p2=rl2(); } }catch(SimRestart&){ r=true; tr=T; }
      ok(r && tr-t0 >= 3000 && tr-t0 <= 4100, "veszhelyzet (blokk 1,5 kB): ujrainditas 3-4 s utan");
      ok(!rl1() && !rl2(), "ujrainditas elott a relek KI");
      ok((rtcMemInfo&0x10000) && ((rtcMemInfo>>8)&0xFF)==2, "RTC: relek BE voltak, ok: toredezett");
    }
    if(m=='D'){
      heapFree=5000; bool r=runTo(8000+120000); ok(!r, "3 egymas utani ujrainditas utan: nincs tobb (csak jelzes)"); ok(rl1(), "relek BE maradnak");
    }
    if(m=='E'){
      heapBlock=1500; bool r=runTo(8000+2500); heapBlock=90000; r|=runTo(8000+40000); ok(!r && rl1(), "2,5 s-os kilenges: nincs ujrainditas");
      heapFree=11000; r=runTo(8000+40000+25000); heapFree=150000; r|=runTo(8000+200000); ok(!r && rl1(), "25 s-os kritikus kilenges: nincs teendo");
      stackFree=200; setTrig(false); r=runTo(8000+200000+40000); ok(r && !rl1(), "verem 200 B (kritikus): relek KI utan ujrainditas (halozat-lepes nelkul)");
    }
    printf("64%c: %s\n", m, fails?"BUKOTT":"RENDBEN"); return fails; }
  if(sc==62){   // sorozatos kieses: szunet, gomb, LED, visszaallas; F_NOMAINS utan nincs auto
    quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; pins[D3]=HIGH; setTrig(true); setup();
    int fails=0; auto ok=[&](bool c,const char*m){ printf("  %s %s\n", c?"OK  ":"HIBA", m); if(!c) fails++; };
    auto runTo=[&](unsigned long t){ while(T<t) loop(); };
    auto drop=[&](unsigned long at){ runTo(at); mains=false; runTo(at+300); mains=true; };
    runTo(7000); ok(rl1()&&rl2(), "indulas aktiv triggerrel");
    drop(10000); runTo(17000); ok(rl1(), "1. kieses utan visszakapcsolt");
    drop(20000); runTo(27000); ok(rl1(), "2. kieses utan visszakapcsolt");
    drop(30000); runTo(45000); ok(!rl1(), "3. kieses utan NINCS visszakapcsolas");
    ok(autoPaused(), "szunet aktiv");
    int fl=0, prev=0; for(unsigned long e=T+3000; T<e;){ loop(); int l=pins[D1]; if(l&&!prev) fl++; prev=l; }
    ok(fl==2, "LED: dupla felvillanas 3 s alatt");
    setTrig(false); runTo(T+500); setTrig(true); runTo(T+500); ok(!rl1(), "uj trigger el szunetben: nincs bekapcsolas");
    pins[PIN_BTN]=LOW; runTo(T+600); pins[PIN_BTN]=HIGH; runTo(T+2000); ok(rl1(), "hosszu gombnyomas szunetben bekapcsol");
    pins[PIN_BTN]=LOW; runTo(T+600); pins[PIN_BTN]=HIGH; runTo(T+3000); ok(!rl1(), "gombbal ki");
    runTo(30300+600000+100); ok(!rl1() && !autoPaused(), "10 perc kieses nelkul: visszaall, de a gombbal kikapcsolt erosito KI marad");
    setTrig(false); runTo(T+500); setTrig(true); runTo(T+3000); ok(rl1(), "uj trigger el: be");
    unsigned long t0=T; for(int i=0;i<3;i++) drop(t0+10000*(i+1)); runTo(T+15000); ok(!rl1() && autoPaused(), "ujabb 3 kieses: szunet");
    runTo(t0+30300+600000+100); ok(rl1() && !autoPaused(), "10 perc kieses nelkul, kezi KI nelkul: visszaall, aktiv triggerre bekapcsol");
    runTo(T+3000); mains=false; runTo(T+20000); ok(!rl1(), "4. kieses (uj sorozat 1.) -> ki, halozat nincs");
    runTo(T+10000); ok(!rl1(), "visszakapcsolas halozat nelkul -> F_NOMAINS, ki"); mains=true;
    runTo(T+700000); ok(!rl1(), "F_NOMAINS utan 10 perc mulva sincs automatikus bekapcsolas");
    setTrig(false); runTo(T+500); setTrig(true); runTo(T+2000); ok(rl1(), "uj trigger el bekapcsol");
    printf("62: %s (%d hiba)\n", fails?"BUKOTT":"RENDBEN", fails); return fails; }
  if(sc==61){   // tartos hiba 24 oran at: 1 = beragadt gomb, 2 = zajos trigger, 3 = 10 s-onkent 200 ms halozatkieses aktiv triggerrel
    int mode=atoi(argv[2]); quiet=!getenv("LOUD"); rr=ESP_RST_EXT; pins[PIN_BTN]=HIGH; pins[D3]=HIGH;
    if(mode==3) setTrig(true);
    hook=[]{ };
    static int md; md=mode;
    scen=[]{ if(md==1 && T>=60000) pins[PIN_BTN]=LOW;
             if(md==2 && T>=60000) pins[D3] = ((T/70)&1) ? LOW : HIGH;
             if(md==3) mains = (T%10000) >= 200; };
    setup();
    long n0 = nvsWrites + nvsBool + nvsUChar;
    { unsigned long hEnd = getenv("HRS") ? atol(getenv("HRS"))*60000UL : 24UL*3600000UL; while(T<hEnd) loop(); }
    long n = nvsWrites + nvsBool + nvsUChar - n0;
    printf("begin %ld; mod %d, 24 ora: NVS iras %ld (%.1f/ora), hibak %lu, kiesesek %lu, bekapcsolasok %lu, RL1 most %d\n", nvsBegins, mode, n, n/24.0,
      (unsigned long)st.faults, (unsigned long)st.mainsLoss, (unsigned long)st.onCount, rl1());
    return 0; }
  if(sc==7){ puts("== S7: hosszu NVS-szeru blokk bekapcsolva (60 ms) nem okozhat hamis kiesest");
    rr=ESP_RST_EXT; setTrig(true);
    scen=[]{ static bool d=false; if(T==15000 && !d){ d=true; T+=60; } };
    setup(); run(17000); }
}
