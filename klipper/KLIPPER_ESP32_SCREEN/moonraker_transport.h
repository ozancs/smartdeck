#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <freertos/queue.h>
#include <atomic>

// Only the network task touches HTTPClient. LVGL remains on the UI task.
struct MoonMessage { char *text; char kind[20]; };
static QueueHandle_t moon_in, moon_out;
static std::atomic<bool> moon_online{false};
static void moon_ui_event(const char *, const char *);
static bool moon_send_queue(QueueHandle_t q,const char *kind,const String &text,bool front=false) {
  MoonMessage m={};strlcpy(m.kind,kind,sizeof(m.kind));
  m.text=(char*)malloc(text.length()+1);if(!m.text)return false;
  memcpy(m.text,text.c_str(),text.length()+1);
  if((front?xQueueSendToFront(q,&m,0):xQueueSend(q,&m,0))!=pdTRUE){free(m.text);return false;}
  return true;
}
static String moon_encode(const String &s) {
  String out;char h[4];for(size_t i=0;i<s.length();++i){unsigned char c=s[i];
    if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')out+=(char)c;
    else {snprintf(h,sizeof(h),"%%%02X",c);out+=h;}}
  return out;
}
static void moon_worker(void *) {
  String host,api,ssid,pass,query;
  uint16_t port=7125;uint32_t poll=0,connect_at=0,discover_at=0,clock_poll=millis()-60000;
  bool discovered=false;
  auto emit=[](const char *kind,const String &value){moon_send_queue(moon_out,kind,value);};
  auto request=[&](const char *method,const String &path,const String &body,String &answer)->int {
    if(WiFi.status()!=WL_CONNECTED || host.isEmpty())return -1;
    WiFiClient client;HTTPClient http;
    http.setConnectTimeout(1200);http.setTimeout(1800);http.setReuse(false);
    if(!http.begin(client,"http://"+host+":"+String(port)+path))return -1;
    if(api.length())http.addHeader("X-Api-Key",api);
    if(body.length())http.addHeader("Content-Type","application/json");
    int code=http.sendRequest(method,(uint8_t*)body.c_str(),body.length());
    if(code>0 && http.getSize()<=512*1024)answer=http.getString();
    http.end();return code;
  };
  for(;;) {
    MoonMessage m;
    if(xQueueReceive(moon_in,&m,pdMS_TO_TICKS(10))==pdTRUE) {
      String value=m.text;free(m.text);
      if(!strcmp(m.kind,"configure")) {
        JsonDocument cfg;auto err=deserializeJson(cfg,value);
        if(err){emit("error","Invalid connection settings");continue;}
        ssid=cfg["ssid"].as<String>();pass=cfg["password"].as<String>();
        host=cfg["host"].as<String>();api=cfg["apiKey"].as<String>();port=cfg["port"]|7125;
        discovered=false;moon_online=false;connect_at=millis();discover_at=0;clock_poll=millis()-60000;
        WiFi.disconnect(false);WiFi.mode(WIFI_STA);WiFi.setSleep(false);
        if(ssid.length())WiFi.begin(ssid.c_str(),pass.c_str());
        emit("connection",ssid.isEmpty()?"Wi-Fi setup required: select a network":
          host.isEmpty()?"Printer setup required: enter Moonraker address":"Connecting to Wi-Fi");continue;
      }
      if(!strcmp(m.kind,"discover")){discovered=false;discover_at=0;continue;}
      if(!strcmp(m.kind,"scan")) {
        WiFi.scanNetworks(true);continue;
      }
      // Commands are never retried: a lost response does not mean the command failed.
      if(WiFi.status()!=WL_CONNECTED){emit("error","Wi-Fi offline; request not sent");continue;}
      JsonDocument job;if(deserializeJson(job,value)){emit("error","Invalid request");continue;}
      String answer;int code=request(job["method"]|"GET",job["path"].as<String>(),job["body"].as<String>(),answer);
      if(code>=200 && code<300)emit(m.kind,answer);
      else emit("error",code<0?"Request timed out; result unknown (not retried)":String("Moonraker HTTP ")+code+(code==401?": API key required":""));
    }
    int scan=WiFi.scanComplete();
    if(scan>=0) {
      JsonDocument d;JsonArray a=d["networks"].to<JsonArray>();
      for(int i=0;i<scan && i<20;++i){JsonObject o=a.add<JsonObject>();o["ssid"]=WiFi.SSID(i);o["rssi"]=WiFi.RSSI(i);o["locked"]=WiFi.encryptionType(i)!=WIFI_AUTH_OPEN;}
      String out;serializeJson(d,out);emit("networks",out);WiFi.scanDelete();
    }
    if(WiFi.status()!=WL_CONNECTED) {
      if(moon_online.exchange(false))emit("connection","Wi-Fi disconnected");
      discovered=false;
      if(ssid.length() && millis()-connect_at>15000){connect_at=millis();WiFi.reconnect();}
      continue;
    }
    if(!discovered && host.length() && millis()-discover_at>3000) {
      discover_at=millis();String answer;
      int code=request("GET","/printer/objects/list","",answer);
      JsonDocument d;
      if(code!=200 || deserializeJson(d,answer) || !d["result"]["objects"].is<JsonArray>()) {
        moon_online=false;emit("connection",code==401?"Moonraker: API key required":"Waiting for Moonraker / Klipper");continue;
      }
      emit("objects",answer);
      JsonDocument q;JsonObject objects=q["objects"].to<JsonObject>();
      for(JsonVariant v:d["result"]["objects"].as<JsonArray>()) {
        String n=v.as<String>();
        if(n=="print_stats"||n=="webhooks"||n=="display_status"||n=="virtual_sdcard"||n=="gcode_move"||n=="toolhead"||n=="exclude_object"||n=="fan"||
           n.startsWith("extruder")||n=="heater_bed"||n.startsWith("heater_generic ")||n.startsWith("temperature_sensor ")||n.startsWith("temperature_fan ")||n.startsWith("fan_generic ")||n.startsWith("heater_fan ")||n.startsWith("controller_fan ")||n.startsWith("output_pin ")) objects[n]=nullptr;
      }
      query="";serializeJson(q,query);discovered=true;
      String info;if(request("GET","/printer/info","",info)==200)emit("info",info);
      const char *name_paths[]={"/server/database/item?namespace=mainsail&key=general.printername","/server/database/item?namespace=fluidd&key=uiSettings.general.instanceName"};
      for(const char *path:name_paths){String answer;JsonDocument identity;
        if(request("GET",path,"",answer)==200 && !deserializeJson(identity,answer) && identity["result"]["value"].is<const char*>()) {
          String name=identity["result"]["value"].as<String>();name.trim();
          if(name.length()){emit("printer_name",answer);break;}
        }
      }
      String config;if(request("POST","/printer/objects/query","{\"objects\":{\"configfile\":[\"settings\"]}}",config)==200)emit("config",config);
    }
    if(discovered && millis()-poll>=500) {
      poll=millis();String answer;int code=request("POST","/printer/objects/query",query,answer);
      if(code==200) {moon_online=true;emit("status",answer);}
      else {moon_online=false;discovered=false;emit("connection","Moonraker disconnected; reconnecting");}
    }
    if(discovered && millis()-clock_poll>=60000){clock_poll=millis();String answer;
      if(request("GET","/machine/proc_stats","",answer)==200)emit("clock",answer);
    }
  }
}
static bool moon_job(const char *kind,const char *method,const String &path,const String &body="",bool priority=false) {
  JsonDocument d;d["method"]=method;d["path"]=path;d["body"]=body;String text;serializeJson(d,text);
  return moon_send_queue(moon_in,kind,text,priority);
}
static void moon_start(const String &config) {
  moon_in=xQueueCreate(24,sizeof(MoonMessage));moon_out=xQueueCreate(12,sizeof(MoonMessage));
  assert(moon_in && moon_out);
  BaseType_t ok=xTaskCreatePinnedToCore(moon_worker,"moonraker",8192,nullptr,1,nullptr,0);assert(ok==pdPASS);
  moon_send_queue(moon_in,"configure",config);
}
static void moon_service() {
  MoonMessage m;int budget=4;
  while(budget-- && xQueueReceive(moon_out,&m,0)==pdTRUE){moon_ui_event(m.kind,m.text);free(m.text);}
}
