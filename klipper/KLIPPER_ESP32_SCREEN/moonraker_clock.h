#pragma once
#include <time.h>
#include <esp_timer.h>

// Time comes from the printer's Moonraker clock, not an Internet service.
// The installer's browser supplies the local UTC offset (minutes east of UTC).
static int moon_clock_offset_minutes=0;
static int64_t moon_clock_epoch=0,moon_clock_sync_us=0;
static void moon_clock_sync(double epoch) {
  if(epoch<1577836800.0 || epoch>4102444800.0)return;
  moon_clock_epoch=(int64_t)epoch;moon_clock_sync_us=esp_timer_get_time();
}
static void moon_clock_text(char *out,size_t size) {
  if(!moon_clock_epoch){strlcpy(out,"--:--",size);return;}
  time_t local=moon_clock_epoch+(esp_timer_get_time()-moon_clock_sync_us)/1000000+moon_clock_offset_minutes*60;
  struct tm tm={};gmtime_r(&local,&tm);strftime(out,size,"%H:%M",&tm);
}
static void moon_clock_tick() {
  static uint32_t last=0;if(millis()-last<1000)return;last=millis();
  char text[8];moon_clock_text(text,sizeof(text));ui_set_clock(text);
}
