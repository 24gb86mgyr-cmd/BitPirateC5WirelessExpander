// Standalone compatibility candidate, not a drop-in replacement for v6.7.
// Arduino-ESP32 4.x API profile. Hardware and compile acceptance required.
#include <Arduino.h>
#include <WiFi.h>
#include "local_config.h"
#if defined(AURORA_THREAD) && defined(AURORA_ZIGBEE)
#error Choose one IEEE 802.15.4 stack
#endif
#if defined(AURORA_THREAD)
#include <OpenThread.h>
#elif defined(AURORA_ZIGBEE)
#include <Zigbee.h>
#endif
static const char* version="v6.9-aurora-candidate";
static WiFiServer server(2323);
static WiFiClient client;
static bool listening=false,meshStarted=false;
static uint32_t lastRetry=0,accepted=0;
static char line[132]{};
static size_t used=0;
static char serialLine[32]{};
static size_t serialUsed=0;
static const char* meshProfile(){
#if defined(AURORA_THREAD)
 return "THREAD";
#elif defined(AURORA_ZIGBEE)
 return "ZIGBEE";
#else
 return "OFF";
#endif
}
static void meshStatus(Print& out){
 out.printf("MESH_PROFILE=%s\nMESH_STARTED=%u\n",meshProfile(),unsigned(meshStarted));
#if defined(AURORA_THREAD)
 if(meshStarted){out.printf("THREAD_ROLE=%d\n",int(OThread.otGetDeviceRole()));out.println("Thread stack initialized without auto-start dataset");}
#elif defined(AURORA_ZIGBEE)
 if(meshStarted){out.printf("ZIGBEE_CONNECTED=%u\n",unsigned(Zigbee.connected()));}
#endif
}
static void dispatch(const char* cmd,Print& out){
 if(!strcmp(cmd,"PING"))out.println("PONG FROM ESP32-C5");
 else if(!strcmp(cmd,"VERSION"))out.printf("ESP32-C5 BRIDGE VERSION: %s\n",version);
 else if(!strcmp(cmd,"INFO")||!strcmp(cmd,"STATUS")||!strcmp(cmd,"NETINFO")||!strcmp(cmd,"BRIDGE STATUS")){
  out.printf("Chip: ESP32-C5\nFirmware: %s\nIP: %s\nRSSI: %d\nFree heap: %u\n",version,WiFi.localIP().toString().c_str(),WiFi.RSSI(),unsigned(ESP.getFreeHeap()));meshStatus(out);
 }else if(!strcmp(cmd,"UPTIME"))out.printf("Uptime (s): %lu\n",(unsigned long)(millis()/1000));
 else if(!strcmp(cmd,"MEMORY"))out.printf("Free heap: %u\nMin free: %u\n",unsigned(ESP.getFreeHeap()),unsigned(ESP.getMinFreeHeap()));
 else if(!strcmp(cmd,"CHANNEL"))out.printf("Channel: %d\n",WiFi.channel());
 else if(!strcmp(cmd,"CAPS")){out.printf("Firmware: %s\nTransport: TCP/2323\nRadio: ESP32-C5 2.4+5 GHz\nMESH_PROFILE=%s\nMESH_STATUS=1\nLEGACY_FEATURES=PARTIAL\n",version,meshProfile());}
 else if(!strcmp(cmd,"COMMANDS"))out.println("PING INFO STATUS NETINFO VERSION UPTIME MEMORY CHANNEL CAPS BRIDGE STATUS COMMANDS MESH STATUS");
 else if(!strcmp(cmd,"MESH STATUS"))meshStatus(out);
 else out.println("ERR unsupported in Aurora candidate");
}
static bool validId(const char* s){for(int i=0;i<8;++i){char c=s[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;}return true;}
static void finishLine(){
 if(used<14||strncmp(line,"@C5 ",4)||line[12]!=' '||!validId(line+4)){client.stop();return;}
 char id[9]{};memcpy(id,line+4,8);
 client.printf("@C5 BEGIN %s\n",id);dispatch(line+13,client);client.printf("@C5 END %s\n",id);client.stop();
}
static void physicalCommand(){
 if(!strcmp(serialLine,"MESH STATUS"))meshStatus(Serial);
 else if(!strcmp(serialLine,"MESH START")&&!meshStarted){
#if defined(AURORA_THREAD)
 OThread.begin(false);meshStarted=bool(OThread);
#elif defined(AURORA_ZIGBEE)
 // Explicit local opt-in; may form/restore coordinator network. No permit-join command.
 if(Zigbee.role(ZIGBEE_COORDINATOR))meshStarted=Zigbee.begin();
#else
 Serial.println("ERR build has no mesh stack");
#endif
 meshStatus(Serial);
 }else Serial.println("Local commands: MESH START / MESH STATUS");
}
void setup(){
 Serial.begin(115200);WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.begin(AURORA_SSID,AURORA_PASSWORD);lastRetry=millis();
 Serial.printf("%s / local MESH START opt-in\n",version);
}
void loop(){
 const uint32_t now=millis();
 if(WiFi.status()==WL_CONNECTED){
  if(!listening){server.begin();listening=true;}
  if(!client||!client.connected()){client.stop();client=server.available();used=0;line[0]=0;accepted=now;}
  if(client&&client.connected()){
   if(uint32_t(now-accepted)>2500){client.stop();}
   else for(unsigned n=0;n<128&&client.available();++n){
    int c=client.read();if(c=='\r')continue;if(c=='\n'){line[used]=0;finishLine();break;}
    if(c<32||c>126||used>=sizeof line-1){client.stop();break;}line[used++]=char(c);
   }
  }
 }else{if(listening){client.stop();server.end();listening=false;}if(uint32_t(now-lastRetry)>=15000){lastRetry=now;WiFi.reconnect();}}
 for(unsigned n=0;n<32&&Serial.available();++n){int c=Serial.read();if(c=='\r')continue;if(c=='\n'){serialLine[serialUsed]=0;physicalCommand();serialUsed=0;}else if(c>=32&&c<=126&&serialUsed<sizeof serialLine-1)serialLine[serialUsed++]=char(c);else serialUsed=0;}
 delay(5);
}
