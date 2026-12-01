#include <Arduino.h>
#include <lvgl.h>
#include <Preferences.h>
#include <TAMC_GT911.h>
#include <ArduinoJson.h>
#include "config.h"
#include "ui_deck.h"
#include "board_io.h"
#include "deck_rgb.h"
#include "deck_touch.h"
#include "moonraker_clock.h"
#include "moonraker_transport.h"
#include "moonraker_model.h"

static Preferences prefs;
static lv_display_t *disp;
static TAMC_GT911 tp(TOUCH_SDA,TOUCH_SCL,TOUCH_INT,TOUCH_RST,SCREEN_WIDTH,SCREEN_HEIGHT);
static String cfg_ssid,cfg_password,cfg_host,cfg_api;
static int cfg_port=7125,cfg_brightness=80;
static bool first_frame=false,screen_asleep=false;
static uint16_t screen_off_idx=3;
static bool saver_enabled=true;
static uint32_t brightness_save_at=0;
#include "touch_calibration.h"
static void set_backlight(int pct) {deck_backlight_write(first_frame?(pct<=0?0:map(constrain(pct,1,100),1,100,30,255)):0);}
static String connection_json(){JsonDocument d;d["ssid"]=cfg_ssid;d["password"]=cfg_password;d["host"]=cfg_host;d["port"]=cfg_port;d["apiKey"]=cfg_api;String s;serializeJson(d,s);return s;}
bool deck_input_press_after(uint32_t when){return (int32_t)(deck_touch_press_at-when)>0;}
void deck_gcode(const char *g){moon_gcode(g);}
void deck_request(const char *r){if(!strcmp(r,"calibrate"))touch_calibration_start();else moon_request(r);}
bool deck_estop(){return moon_gcode("M112");}
void deck_brightness(int pct){cfg_brightness=constrain(pct,5,100);brightness_save_at=millis()+1500;set_backlight(cfg_brightness);}
void deck_screen_off_idx(uint16_t v){screen_off_idx=v;prefs.putUShort("scroff",v);}
void deck_deep_sleep_idx(uint16_t v){prefs.putUShort("dsleep",v);}
void deck_theme(int v){prefs.putInt("theme",v);}
void deck_saver(int v){saver_enabled=v;prefs.putInt("saver",v);}
void deck_conn(int){/* Wi-Fi / Moonraker is the only transport. */}
void deck_lock(int v){prefs.putInt("lock",v);}
void deck_invz(int v){prefs.putInt("invz",v);}
void deck_chartmask_save(uint32_t v){prefs.putUInt("chart",v);}
void deck_macflags_save(const uint32_t *f,int nf,const uint32_t *h,int nh){prefs.putBytes("fav",f,nf*4);prefs.putBytes("hidden",h,nh*4);}
void deck_wifi_save(const char *ssid,const char *pass,const char *host,int port){
  String h=host;h.trim();
  if(h.indexOf('/')>=0||h.indexOf(' ')>=0||h.indexOf(':')>=0||port<1||port>65535){ui_toast("Enter hostname or IP, and a valid port");return;}
  cfg_ssid=ssid;cfg_password=pass;cfg_host=h;cfg_port=port;
  prefs.putString("ssid",cfg_ssid);prefs.putString("password",cfg_password);prefs.putString("host",cfg_host);prefs.putInt("port",cfg_port);
}
void deck_wifi_api_save(const char *api){cfg_api=api;prefs.putString("api",cfg_api);}
void deck_wifi_scan(){moon_send_queue(moon_in,"scan","");}
void deck_wifi_test(){moon_send_queue(moon_in,"configure",connection_json());}
void deck_ota_start(){ui_toast("Use the browser installer to update firmware");}
static void touch_read(lv_indev_t *indev,lv_indev_data_t *data){
  data->continue_reading=deck_touch_read(tp);if(deck_touch_cancelled)lv_indev_wait_release(indev);
  int x=tp.points[0].x,y=tp.points[0].y;
#ifdef EKRAN_7INCH
  x=SCREEN_WIDTH-1-x;y=SCREEN_HEIGHT-1-y;
#endif
  if(screen_asleep && tp.isTouched){screen_asleep=false;set_backlight(cfg_brightness);lv_display_trigger_activity(disp);lv_indev_wait_release(indev);data->state=LV_INDEV_STATE_RELEASED;return;}
  if(touch_calibrating){
    static bool was_down=false;
    if(tp.isTouched){touch_raw[touch_stage][0]=x;touch_raw[touch_stage][1]=y;}
    if(was_down&&!tp.isTouched)touch_capture=true;
    was_down=tp.isTouched;data->state=LV_INDEV_STATE_RELEASED;return;
  }
  data->point.x=constrain(lroundf(touch_matrix[0]*x+touch_matrix[1]*y+touch_matrix[2]),0,799);
  data->point.y=constrain(lroundf(touch_matrix[3]*x+touch_matrix[4]*y+touch_matrix[5]),0,479);
  data->state=tp.isTouched?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;
}
static void serial_configure(const String &line) {
  JsonDocument d;
  if(deserializeJson(d,line) || d["op"]!="configure") {Serial.println("{\"ok\":false,\"error\":\"Invalid request\"}");return;}
  String host=d["host"]|"",ssid=d["ssid"]|"",password=d["password"]|"",api=d["apiKey"]|"";
  int port=d["port"]|7125;
  int offset=d["utcOffsetMinutes"]|moon_clock_offset_minutes;
  if(offset < -720 || offset > 840){Serial.println("{\"ok\":false,\"error\":\"Invalid UTC offset\"}");return;}
  if(host.isEmpty()||host.length()>128||host.indexOf('/')>=0||host.indexOf(':')>=0||host.indexOf(' ')>=0||ssid.isEmpty()||ssid.length()>32||password.length()>64||api.length()>128||port<1||port>65535){Serial.println("{\"ok\":false,\"error\":\"Invalid connection settings\"}");return;}
  const char *roles[]={"chamber","aux","light"};
  for(auto role:roles) {
    String name=d[role]|"";
    if(name.length()>120||name.indexOf('\n')>=0||name.indexOf('\r')>=0||name.indexOf('\"')>=0){Serial.println("{\"ok\":false,\"error\":\"Invalid object name\"}");return;}
  }
  deck_wifi_save(ssid.c_str(),password.c_str(),host.c_str(),port);deck_wifi_api_save(api.c_str());
  moon_clock_offset_minutes=offset;prefs.putInt("utc_offset",offset);
  configured_chamber=d["chamber"]|"";configured_aux=d["aux"]|"";configured_light=d["light"]|"";
  prefs.putString("chamber",configured_chamber);prefs.putString("aux",configured_aux);prefs.putString("light",configured_light);
  ui_wifi_prefs(1,cfg_ssid.c_str(),cfg_password.c_str(),cfg_host.c_str(),cfg_port);ui_wifi_api_pref(cfg_api.c_str());
  deck_rgb_restart();deck_wifi_test();Serial.println("{\"ok\":true,\"saved\":true}");
}
void setup(){
  Serial.begin(115200);deck_board_begin();
  heap_caps_malloc_extmem_enable(1024);
  prefs.begin("moon_deck",false);
  moon_clock_offset_minutes=prefs.getInt("utc_offset",0);
  // One-time migration on this device; no credentials are compiled into firmware.
  if(!prefs.isKey("ssid")) {
    Preferences old;
    if(old.begin("klvcfg",true)) {
      prefs.putString("ssid",old.getString("wssid",""));
      prefs.putString("password",old.getString("wpass",""));
      prefs.putString("host",old.getString("wip",""));
      prefs.putString("api",old.getString("wapi",""));
      prefs.putInt("port",old.getUShort("wport",7125));
      old.end();
    }
  }
  if(!prefs.getBool("ui_migrated",false)) {
    Preferences old;
    if(old.begin("klvcfg",true)) {
      const char *keys[]={"theme","saver","lock","invz"};
      for(auto key:keys)if(!prefs.isKey(key))prefs.putInt(key,old.getUChar(key,1));
      if(!prefs.isKey("scroff"))prefs.putUShort("scroff",old.getUChar("scroff",3));
      if(!prefs.isKey("chart"))prefs.putUInt("chart",old.getUInt("chartoff",0));
      const char *source[]={"macfav","machid"},*target[]={"fav","hidden"};
      for(int i=0;i<2;++i)if(!prefs.isKey(target[i])){
        uint32_t values[32];size_t bytes=old.getBytesLength(source[i]);
        if(bytes && bytes<=sizeof(values) && bytes%4==0 && old.getBytes(source[i],values,bytes)==bytes)prefs.putBytes(target[i],values,bytes);
      }
      old.end();
    }
    prefs.putBool("ui_migrated",true);
  }
  if(!prefs.getBool("bl_v2",false)){prefs.putInt("bright",100);prefs.putBool("bl_v2",true);}
  cfg_ssid=prefs.getString("ssid","");cfg_password=prefs.getString("password","");cfg_host=prefs.getString("host","");cfg_port=prefs.getInt("port",7125);cfg_api=prefs.getString("api","");cfg_brightness=prefs.getInt("bright",80);
  configured_chamber=prefs.getString("chamber","");configured_aux=prefs.getString("aux","");configured_light=prefs.getString("light","");
  lv_init();lv_tick_set_cb([]()->uint32_t{return millis();});
  for(int i=0;i<2;++i){void *pool=heap_caps_malloc(256*1024,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);assert(pool);lv_mem_add_pool(pool,256*1024);}
  disp=deck_rgb_begin();deck_touch_begin();
  lv_indev_t *in=lv_indev_create();lv_indev_set_type(in,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(in,touch_read);lv_timer_set_period(lv_indev_get_read_timer(in),5);
  screen_off_idx=prefs.getUShort("scroff",3);saver_enabled=prefs.getInt("saver",1);
  ui_deck_prefs(cfg_brightness,prefs.getUShort("scroff",3),prefs.getUShort("dsleep",0),prefs.getInt("theme",1),prefs.getInt("saver",1));
  ui_wifi_prefs(1,cfg_ssid.c_str(),cfg_password.c_str(),cfg_host.c_str(),cfg_port);ui_wifi_api_pref(cfg_api.c_str());
  ui_lock_pref(prefs.getInt("lock",1));ui_invz_pref(prefs.getInt("invz",0));ui_chart_pref(prefs.getUInt("chart",0));
  uint32_t fav[32],hidden[32];int nf=prefs.getBytes("fav",fav,sizeof(fav))/4,nh=prefs.getBytes("hidden",hidden,sizeof(hidden))/4;ui_macflags_prefs(fav,nf,hidden,nh);
  ui_deck_init();
  bool calibrated=prefs.getString("touch_board","")==DECK_BOARD_ID && prefs.getBytesLength("touch")==sizeof(touch_matrix);
  if(calibrated)prefs.getBytes("touch",touch_matrix,sizeof(touch_matrix));else touch_calibration_start();
  if(calibrated && (cfg_ssid.isEmpty()||cfg_host.isEmpty()))ui_open_connection();
  lv_refr_now(disp);deck_backlight_attach();first_frame=true;set_backlight(cfg_brightness);
  moon_start(connection_json());Serial.printf("[boot] Klipper SmartDeck %s board=%s Wi-Fi/Moonraker only\n",UI_DECK_VER,DECK_BOARD_ID);
}
void loop(){
  lv_timer_handler();touch_calibration_update();moon_service();moon_clock_tick();deck_rgb_stats();
  if(brightness_save_at && (int32_t)(millis()-brightness_save_at)>=0 && !tp.isTouched){brightness_save_at=0;prefs.putInt("bright",cfg_brightness);deck_rgb_restart();}

  static const uint32_t off_ms[]={0,30000,60000,120000,300000,600000};
  if(!touch_calibrating && screen_off_idx<6 && off_ms[screen_off_idx] && lv_display_get_inactive_time(disp)>off_ms[screen_off_idx]) {
    if(saver_enabled)ui_saver_show();else if(!screen_asleep){screen_asleep=true;set_backlight(0);}
  }
  static String line;
  while(Serial.available()){char c=Serial.read();if(c=='\n'){
    if(line.startsWith("{"))serial_configure(line);
    else if(line=="identify")Serial.printf("{\"board\":\"%s\",\"version\":\"%s\"}\n",DECK_BOARD_ID,UI_DECK_VER);
    else if(line=="wifi-scan")deck_wifi_scan();
    else if(line=="wifi-status")Serial.printf("[wifi] configured network=%s status=%d reason=%d\n",cfg_ssid.c_str(),(int)WiFi.status(),moon_wifi_reason.load());
    else if(line=="clock-status"){char text[8];moon_clock_text(text,sizeof(text));Serial.printf("[clock] %s UTC offset=%d synced=%d\n",text,moon_clock_offset_minutes,(int)(moon_clock_epoch!=0));}
    else if(line.startsWith("clock-zone ")){char *end=nullptr;long offset=strtol(line.c_str()+11,&end,10);if(end!=line.c_str()+11 && *end==0 && offset>=-720 && offset<=840){moon_clock_offset_minutes=offset;prefs.putInt("utc_offset",offset);Serial.printf("[clock] UTC offset saved: %ld\n",offset);}else Serial.println("[clock] invalid UTC offset");}
    else if(line=="status")Serial.printf("[connection] wifi=%d moonraker=%d calibration=%d host=%s brightness=%d heap=%u\n",(int)WiFi.status(),(int)moon_online.load(),(int)touch_calibrating,cfg_host.c_str(),cfg_brightness,ESP.getFreeHeap());
    else if(line.startsWith("backlight ")){int hz,pct;if(sscanf(line.c_str(),"backlight %d %d",&hz,&pct)==2 && hz>=100 && hz<=10000 && pct>=0 && pct<=100 && GFX_BL>=0){ledcChangeFrequency(GFX_BL,hz,BL_PWM_RESOLUTION);set_backlight(pct);Serial.printf("[backlight] %d Hz %d percent\n",hz,pct);}}
    else if(line=="rgb-restart")deck_rgb_restart();
    else if(line=="render-direct")deck_render_mode(true);
    else if(line=="render-partial")deck_render_mode(false);
    else if(line=="calibrate")touch_calibration_start();
    else if(line=="bench")deck_rgb_benchmark();
    else if(line=="bench-stop")deck_bench_close();
    else if(line=="ui-home")ui_design_review(0);
    else if(line=="ui-design-audit")ui_design_review(7);
    line="";
  }else if(c!='\r' && line.length()<4096)line+=c;}
  delay(1);
}
