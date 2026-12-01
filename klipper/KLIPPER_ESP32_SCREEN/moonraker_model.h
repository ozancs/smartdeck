#pragma once
#include <vector>
#include <algorithm>
static std::vector<String> moon_objects,moon_macros;
static String chamber_object,aux_object,light_object,active_extruder="extruder";
static String configured_chamber,configured_aux,configured_light;
static String moon_printer_name;
static bool moon_has(const String &n){return std::find(moon_objects.begin(),moon_objects.end(),n)!=moon_objects.end();}
static String object_name(const String &s){int p=s.indexOf(' ');return p<0?s:s.substring(p+1);}
static bool name_contains(const String &s,const char *part){String n=s;n.toLowerCase();return n.indexOf(part)>=0;}
static void moon_request(const char *what);
static void moon_discover(JsonArray objects) {
  moon_objects.clear();moon_macros.clear();chamber_object="";aux_object="";light_object="";
  std::vector<String> chambers,auxes,lights,case_lights;
  for(JsonVariant v:objects) {
    String n=v.as<String>();moon_objects.push_back(n);
    if(n.startsWith("gcode_macro ") && n.length()>12 && n.length()<140 && n[12]!='_')moon_macros.push_back(n.substring(12));
    if(n.startsWith("heater_generic ") && (name_contains(n,"chamber")||name_contains(n,"enclosure")))chambers.push_back(n);
    if(n.startsWith("fan_generic ") && name_contains(n,"aux"))auxes.push_back(n);
    if(n.startsWith("output_pin ") && (name_contains(n,"light")||name_contains(n,"led"))) {
      lights.push_back(n);
      if(name_contains(n,"case")||name_contains(n,"kasa")||name_contains(n,"enclosure"))case_lights.push_back(n);
    }
  }
  if(chambers.size()==1)chamber_object=chambers[0];
  if(auxes.size()==1)aux_object=auxes[0];
  if(case_lights.size()==1)light_object=case_lights[0];else if(lights.size()==1)light_object=lights[0];
  if(moon_has(configured_chamber) && configured_chamber.startsWith("heater_generic "))chamber_object=configured_chamber;
  if(moon_has(configured_aux) && configured_aux.startsWith("fan_generic "))aux_object=configured_aux;
  if(moon_has(configured_light) && configured_light.startsWith("output_pin "))light_object=configured_light;
  std::sort(moon_macros.begin(),moon_macros.end());
  ui_macros_begin(moon_macros.size());for(auto &n:moon_macros)ui_macros_add(n.c_str());ui_macros_end();
}
static void moon_status(JsonObject s) {
  const char *state=s["print_stats"]["state"]|"standby";
  bool ready=String(s["webhooks"]["state"]|"ready")=="ready";
  char health[48];
  snprintf(health,sizeof(health),"%d dBm",WiFi.RSSI());ui_sys_set(2,0,health);
  ui_sys_set(2,1,"Wi-Fi / HTTP");snprintf(health,sizeof(health),"%lu min",millis()/60000UL);ui_sys_set(2,2,health);
  snprintf(health,sizeof(health),"%u KB",ESP.getFreeHeap()/1024);ui_sys_set(2,3,health);ui_sys_set(2,4,"544 KB");ui_sys_set(2,5,UI_DECK_VER);
  ui_sys_set(1,0,ready?"Ready":"Not ready");
  ui_set_link(true);ui_set_pair(true,"Wi-Fi");ui_set_bridge(true);ui_set_rssi(WiFi.RSSI(),true);
  ui_set_state(ready?state:"error",!strcmp(state,"printing"),!strcmp(state,"paused"),true);
  ui_set_filename(s["print_stats"]["filename"]|"");
  float progress=s["display_status"]["progress"]|s["virtual_sdcard"]["progress"].as<float>();
  ui_set_progress(lroundf(progress*100));
  ui_set_layer(s["print_stats"]["info"]["current_layer"]|0,s["print_stats"]["info"]["total_layer"]|0);
  JsonArray xyz=s["gcode_move"]["gcode_position"].as<JsonArray>();
  if(xyz.size()>=3)ui_set_pos(xyz[0],xyz[1],xyz[2]);
  ui_set_zoffset(s["gcode_move"]["homing_origin"][2]|0.f);
  ui_set_speed(lroundf((s["gcode_move"]["speed_factor"]|1.f)*100));
  ui_set_flow(lroundf((s["gcode_move"]["extrude_factor"]|1.f)*100));
  active_extruder=s["toolhead"]["extruder"]|"extruder";
  if(s[active_extruder].is<JsonObject>())ui_set_heat(0,lroundf(s[active_extruder]["temperature"]|0.f),lroundf(s[active_extruder]["target"]|0.f),true);
  if(s["heater_bed"].is<JsonObject>())ui_set_heat(1,lroundf(s["heater_bed"]["temperature"]|0.f),lroundf(s["heater_bed"]["target"]|0.f),true);
  ui_xtra_begin();int other_fan=2;
  for(JsonPair p:s) {
    String n=p.key().c_str();JsonObject o=p.value().as<JsonObject>();
    if(n==chamber_object)ui_set_heat(2,lroundf(o["temperature"]|0.f),lroundf(o["target"]|0.f),true);
    else if(n.startsWith("temperature_sensor ")||n.startsWith("temperature_fan ")||n.startsWith("heater_generic ")) {
      if(name_contains(n,"chamber") && chamber_object.isEmpty())ui_set_heat(2,lroundf(o["temperature"]|0.f),0,false);
      else if(name_contains(n,"power")||name_contains(n,"guc"))ui_set_heat(4,lroundf(o["temperature"]|0.f),0,false);
      else ui_xtra_add(object_name(n).c_str(),o["temperature"]|0.f);
    }
    if(n=="fan")ui_set_fan(0,lroundf((o["speed"]|0.f)*100));
    else if(n==aux_object)ui_set_fan(1,lroundf((o["speed"]|0.f)*100));
    else if((n.startsWith("heater_fan ")||n.startsWith("controller_fan ")||n.startsWith("fan_generic ")||n.startsWith("temperature_fan ")) && other_fan<4){ui_set_fan_name(other_fan,object_name(n).c_str());ui_set_fan(other_fan++,lroundf((o["speed"]|0.f)*100));}
    if(n==light_object)ui_set_led((o["value"]|0.f)>0);
  }
  while(other_fan<4){ui_set_fan_name(other_fan,"--");ui_set_fan(other_fan++,0);}
  ui_xtra_end();
}
static void moon_ui_event(const char *kind,const char *text) {
  if(!strcmp(kind,"error")||!strcmp(kind,"connection"))Serial.printf("[moon] %s: %s\n",kind,text);
  if(!strcmp(kind,"error")){ui_console_line(UI_CON_ERR,text);ui_toast(text);return;}
  if(!strcmp(kind,"connection")){ui_set_link(false);ui_set_bridge(false);ui_wifi_test_line(text);return;}
  JsonDocument d;auto error=deserializeJson(d,text);
  if(error){Serial.printf("[moon] JSON %s: %s\n",kind,error.c_str());ui_console_line(UI_CON_ERR,"Invalid Moonraker response");return;}
  if(!d["error"].isNull()){String message=d["error"]["message"]|"Moonraker rejected the request";ui_console_line(UI_CON_ERR,message.c_str());ui_toast(message.c_str());return;}
  JsonVariant r=d["result"];
  if(!strcmp(kind,"objects")){moon_printer_name="";moon_discover(r["objects"].as<JsonArray>());}
  else if(!strcmp(kind,"status"))moon_status(r["status"].as<JsonObject>());
  else if(!strcmp(kind,"info")){if(moon_printer_name.isEmpty())ui_set_printer_name(r["hostname"]|"Klipper");ui_sys_host(r["hostname"]|"");ui_wifi_test_line("Moonraker connected");}
  else if(!strcmp(kind,"printer_name")){moon_printer_name=r["value"].as<String>();moon_printer_name.trim();if(moon_printer_name.length()){ui_set_printer_name(moon_printer_name.c_str());Serial.printf("[printer] display name: %s\n",moon_printer_name.c_str());}}
  else if(!strcmp(kind,"clock")){JsonArray samples=r["moonraker_stats"].as<JsonArray>();if(samples.size())moon_clock_sync(samples[samples.size()-1]["time"]|0.0);}
  else if(!strcmp(kind,"config")){
    JsonObject c=r["status"]["configfile"]["settings"].as<JsonObject>();
    ui_objs_bed(c["stepper_x"]["position_max"]|200,c["stepper_y"]["position_max"]|200);
  }
  else if(!strcmp(kind,"files")) {
    struct File {String name;double modified;};std::vector<File> files;
    for(JsonObject f:r.as<JsonArray>()){String name=f["path"].as<String>();if(name.length()<512)files.push_back({name,f["modified"]|0.0});}
    std::sort(files.begin(),files.end(),[](const File&a,const File&b){return a.modified>b.modified;});
    int count=std::min((int)files.size(),200);ui_files_begin(count);
    for(int i=0;i<count;++i)ui_files_add(files[i].name.c_str());ui_files_end();
  } else if(!strcmp(kind,"meta")) {
    char b[80];ui_preprint_name(r["filename"]|"");
    snprintf(b,sizeof(b),"%ld min",(long)((r["estimated_time"]|0.f)/60));ui_preprint_set(0,b);
    snprintf(b,sizeof(b),"%.1f g",r["filament_weight_total"]|0.f);ui_preprint_set(1,b);
    snprintf(b,sizeof(b),"%.2f mm",r["layer_height"]|0.f);ui_preprint_set(2,b);
    snprintf(b,sizeof(b),"%d / %d C",r["first_layer_extr_temp"]|0,r["first_layer_bed_temp"]|0);ui_preprint_set(3,b);ui_preprint_end();
  } else if(!strcmp(kind,"endstops")){
    const char *axes[]={"x","y","z"};for(int i=0;i<3;++i)ui_endstop_set(i,r[axes[i]]|"--");ui_endstop_end("now");
  } else if(!strcmp(kind,"networks")){
    JsonArray a=d["networks"].as<JsonArray>();ui_wifi_nets_begin(a.size());
    for(JsonObject o:a)ui_wifi_nets_add(o["ssid"]|"",o["rssi"]|0,o["locked"]|false);ui_wifi_nets_end();
  } else if(!strcmp(kind,"command")){ui_console_line(UI_CON_INFO,"Moonraker: command completed");}
  else if(!strcmp(kind,"delete")){moon_request("files");}
}
static void moon_request(const char *what) {
  String w=what;
  if(w=="macros"){ui_macros_begin(moon_macros.size());for(auto &n:moon_macros)ui_macros_add(n.c_str());ui_macros_end();return;}
  if(w=="files")moon_job("files","GET","/server/files/list?root=gcodes");
  else if(w.startsWith("meta:"))moon_job("meta","GET","/server/files/metadata?filename="+moon_encode(w.substring(5)));
  else if(w.startsWith("del:"))moon_job("delete","DELETE","/server/files/gcodes/"+moon_encode(w.substring(4)));
  else if(w=="es")moon_job("endstops","GET","/printer/query_endstops/status");
  else if(w=="sys")moon_job("info","GET","/printer/info");
  else if(w.startsWith("thumb:")||w.startsWith("need:"))return;
  else ui_toast("This feature is not available on this connection");
}
static bool moon_gcode(String g) {
  if(!moon_online){ui_toast("Moonraker offline; command not sent");return false;}
  String path="/printer/gcode/script";JsonDocument body;
  if(g=="M112")return moon_job("command","POST","/printer/emergency_stop","",true);
  if(g=="SHUTDOWN_MACHINE")return moon_job("command","POST","/machine/shutdown");
  if(g=="REBOOT_MACHINE")return moon_job("command","POST","/machine/reboot");
  if(g.startsWith("DECK_LIGHT ")) {
    if(light_object.isEmpty()){ui_toast("No light output configured");return false;}
    g="SET_PIN PIN=\""+object_name(light_object)+"\" VALUE="+g.substring(11);
  }
  if(g.startsWith("PID_CALIBRATE HEATER=extruder "))g.replace("HEATER=extruder ","HEATER="+active_extruder+" ");
  if(g.startsWith("M141 S")){
    if(chamber_object.isEmpty()){ui_toast("No chamber heater configured");return false;}
    g="SET_HEATER_TEMPERATURE HEATER=\""+object_name(chamber_object)+"\" TARGET="+g.substring(6);
  }
  if(g.startsWith("M106 P2 S")){
    if(aux_object.isEmpty()){ui_toast("No auxiliary fan configured");return false;}
    g="SET_FAN_SPEED FAN=\""+object_name(aux_object)+"\" SPEED="+String(constrain(g.substring(9).toFloat()/255.f,0.f,1.f),4);
  }
  if(g=="Z_TILT_ADJUST" && !moon_has("z_tilt")){ui_toast("Z-Tilt is unavailable");return false;}
  if(g=="BED_MESH_CALIBRATE" && !moon_has("bed_mesh")){ui_toast("Bed mesh is unavailable");return false;}
  if(g.startsWith("SDCARD_PRINT_FILE FILENAME=\"")){
    String file=g.substring(strlen("SDCARD_PRINT_FILE FILENAME=\""));if(file.endsWith("\""))file.remove(file.length()-1);
    body["filename"]=file;path="/printer/print/start";
  }else body["script"]=g;
  String json;serializeJson(body,json);
  if(!moon_job("command","POST",path,json)){ui_toast("Command queue full; not sent");return false;}
  return true;
}
