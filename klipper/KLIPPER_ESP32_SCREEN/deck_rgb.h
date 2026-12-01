#pragma once
#include <esp_lcd_panel_rgb.h>
#include <esp_lcd_panel_ops.h>
#include <freertos/semphr.h>
#include <esp_timer.h>


static esp_lcd_panel_handle_t deck_panel = nullptr;
static SemaphoreHandle_t deck_frame_sem;
static volatile uint32_t deck_scan_frames = 0;
static volatile uint32_t deck_vsync_frames = 0;
static bool IRAM_ATTR deck_vsync_done(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
  ++deck_vsync_frames;
  return false;
}
static uint16_t *deck_fbs[2] = {};
static uint8_t deck_back = 1;
static void *deck_partial_buffer = nullptr;
static size_t deck_partial_bytes = 0;
static bool deck_direct_mode = false;
static lv_area_t deck_dirty[64];
static uint16_t deck_dirty_count = 0;
static bool deck_dirty_full = false;
static uint32_t deck_draw_frames = 0, deck_flush_us = 0, deck_flush_max = 0;
static bool IRAM_ATTR deck_frame_done(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
  BaseType_t wake = pdFALSE;
  ++deck_scan_frames;
  xSemaphoreGiveFromISR(deck_frame_sem, &wake);
  return wake == pdTRUE;
}
#ifdef EKRAN_5INCH
#include "deck_rgb_small.h"
#else
static void deck_rgb_restart() {ESP_ERROR_CHECK(esp_lcd_rgb_panel_restart(deck_panel));}
static void deck_rgb_flush(lv_display_t *d, const lv_area_t *area, uint8_t *pixels) {
  uint64_t started = esp_timer_get_time();
  const size_t width = area->x2-area->x1+1;
  const size_t height = area->y2-area->y1+1;
  lv_area_t native=*area;
#if PANEL_WIDTH != SCREEN_WIDTH || PANEL_HEIGHT != SCREEN_HEIGHT
  native.x1=(area->x1*PANEL_WIDTH+SCREEN_WIDTH-1)/SCREEN_WIDTH;
  native.y1=(area->y1*PANEL_HEIGHT+SCREEN_HEIGHT-1)/SCREEN_HEIGHT;
  native.x2=((area->x2+1)*PANEL_WIDTH+SCREEN_WIDTH-1)/SCREEN_WIDTH-1;
  native.y2=((area->y2+1)*PANEL_HEIGHT+SCREEN_HEIGHT-1)/SCREEN_HEIGHT-1;
  const uint16_t *source=reinterpret_cast<const uint16_t *>(pixels);
  for(int y=native.y1;y<=native.y2;++y){
    const uint16_t *row=source+(y*SCREEN_HEIGHT/PANEL_HEIGHT-area->y1)*width;
    uint16_t *target=deck_fbs[deck_back]+y*PANEL_WIDTH;
    for(int x=native.x1;x<=native.x2;++x)target[x]=row[x*SCREEN_WIDTH/PANEL_WIDTH-area->x1];
  }
#else
  uint16_t *target=deck_fbs[deck_back]+area->y1*PANEL_WIDTH+area->x1;
  const uint16_t *source=reinterpret_cast<const uint16_t *>(pixels);
  for(size_t row=0;row<height;++row){memcpy(target,source,width*2);target+=PANEL_WIDTH;source+=width;}
#endif
  if(deck_dirty_count<64) deck_dirty[deck_dirty_count++]=native;
  else deck_dirty_full=true;
  if(lv_display_flush_is_last(d)) {
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(deck_panel,0,0,PANEL_WIDTH,PANEL_HEIGHT,deck_fbs[deck_back]));
    xSemaphoreTake(deck_frame_sem,0);
    if(xSemaphoreTake(deck_frame_sem,pdMS_TO_TICKS(250))!=pdTRUE) {
      Serial.println("[rgb] frame completion timeout");ESP.restart();
    }
    // Synchronize damage into the retired framebuffer, after scan completion.
    uint16_t *old_front=deck_fbs[deck_back^1];
    const uint16_t *new_front=deck_fbs[deck_back];
    if(deck_dirty_full) memcpy(old_front,new_front,PANEL_WIDTH*PANEL_HEIGHT*2);
    else for(uint16_t i=0;i<deck_dirty_count;++i) {
      const lv_area_t &r=deck_dirty[i];
      for(int y=r.y1;y<=r.y2;++y) {
        size_t offset=y*PANEL_WIDTH+r.x1;
        memcpy(old_front+offset,new_front+offset,(r.x2-r.x1+1)*2);
      }
    }
    deck_dirty_count=0;deck_dirty_full=false;deck_back^=1;
    uint32_t us=esp_timer_get_time()-started;
    deck_flush_us+=us;if(us>deck_flush_max)deck_flush_max=us;
    ++deck_draw_frames;
  }
  lv_display_flush_ready(d);
}
static void deck_rgb_flush_direct(lv_display_t *d,const lv_area_t *,uint8_t *pixels) {
  if(lv_display_flush_is_last(d)) {
    uint64_t started=esp_timer_get_time();
    ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(deck_panel,0,0,PANEL_WIDTH,PANEL_HEIGHT,pixels));
    xSemaphoreTake(deck_frame_sem,0);
    if(xSemaphoreTake(deck_frame_sem,pdMS_TO_TICKS(250))!=pdTRUE) {Serial.println("[rgb] direct timeout");ESP.restart();}
    deck_back=(pixels==reinterpret_cast<uint8_t *>(deck_fbs[0]))?1:0;
    uint32_t us=esp_timer_get_time()-started;
    deck_flush_us+=us;if(us>deck_flush_max)deck_flush_max=us;++deck_draw_frames;
  }
  lv_display_flush_ready(d);
}
static void deck_render_mode(bool direct) {
#if PANEL_WIDTH != SCREEN_WIDTH || PANEL_HEIGHT != SCREEN_HEIGHT
  if(direct){Serial.println("[render] scaled panels use partial rendering");return;}
#endif
  if(direct==deck_direct_mode) return;
  lv_display_t *d=lv_display_get_default();
  if(direct) {
    lv_display_set_buffers(d,deck_fbs[deck_back],deck_fbs[deck_back^1],PANEL_WIDTH*PANEL_HEIGHT*2,LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(d,deck_rgb_flush_direct);
  } else {
    memcpy(deck_fbs[deck_back],deck_fbs[deck_back^1],PANEL_WIDTH*PANEL_HEIGHT*2);
    deck_dirty_count=0;deck_dirty_full=false;
    lv_display_set_buffers(d,deck_partial_buffer,nullptr,deck_partial_bytes,LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(d,deck_rgb_flush);
  }
  deck_direct_mode=direct;
  lv_obj_invalidate(lv_screen_active());
  Serial.printf("[render] %s\n",direct?"DIRECT":"SRAM PARTIAL");
}
static void deck_memory_speed() {
  const size_t bytes=PANEL_WIDTH*PANEL_HEIGHT*2;
  uint64_t start=esp_timer_get_time();
  memcpy(deck_fbs[deck_back],deck_fbs[deck_back^1],bytes);
  uint32_t p2p=esp_timer_get_time()-start;
  start=esp_timer_get_time();
  for(size_t offset=0;offset<bytes;) {
    size_t n=min(deck_partial_bytes,bytes-offset);
    memcpy(reinterpret_cast<uint8_t *>(deck_fbs[deck_back])+offset,deck_partial_buffer,n);offset+=n;
  }
  uint32_t s2p=esp_timer_get_time()-start;
  memcpy(deck_fbs[deck_back],deck_fbs[deck_back^1],bytes);
  Serial.printf("[memory] 768000 bytes: PSRAM->PSRAM=%lu us SRAM->PSRAM=%lu us\n",(unsigned long)p2p,(unsigned long)s2p);
  lv_obj_invalidate(lv_screen_active());
}
static lv_display_t *deck_rgb_begin() {
  deck_frame_sem = xSemaphoreCreateBinary();
  assert(deck_frame_sem);
  esp_lcd_rgb_panel_config_t c = {};
  c.clk_src = LCD_CLK_SRC_DEFAULT;
  c.data_width = 16;
  c.bits_per_pixel = 16;
  c.num_fbs = 2;
  c.bounce_buffer_size_px = PANEL_WIDTH * 20;
  c.dma_burst_size = 64;
#if defined(DECK_WAVE)
  c.hsync_gpio_num=46;c.vsync_gpio_num=3;c.de_gpio_num=5;c.pclk_gpio_num=7;c.disp_gpio_num=-1;
  const int pins[16]={14,38,18,17,10,39,0,45,48,47,21,1,2,42,41,40};memcpy(c.data_gpio_nums,pins,sizeof(pins));
  c.timings.pclk_hz=16000000;c.timings.h_res=PANEL_WIDTH;c.timings.v_res=PANEL_HEIGHT;
  c.timings.hsync_front_porch=8;c.timings.hsync_pulse_width=4;c.timings.hsync_back_porch=8;
  c.timings.vsync_front_porch=8;c.timings.vsync_pulse_width=4;c.timings.vsync_back_porch=8;
  c.timings.flags.hsync_idle_low=true;c.timings.flags.vsync_idle_low=true;
#elif defined(DECK_GUITION) || defined(DECK_MATOUCH)
  c.hsync_gpio_num=39;c.vsync_gpio_num=41;c.de_gpio_num=40;c.pclk_gpio_num=42;c.disp_gpio_num=-1;
  const int pins[16]={8,3,46,9,1,5,6,7,15,16,4,45,48,47,21,14};memcpy(c.data_gpio_nums,pins,sizeof(pins));
  c.timings.pclk_hz=16000000;c.timings.h_res=PANEL_WIDTH;c.timings.v_res=PANEL_HEIGHT;
#ifdef DECK_UHD
  c.timings.hsync_front_porch=40;c.timings.hsync_pulse_width=48;c.timings.hsync_back_porch=128;
  c.timings.vsync_front_porch=13;c.timings.vsync_pulse_width=3;c.timings.vsync_back_porch=45;
#elif defined(DECK_MATOUCH)
  c.timings.hsync_front_porch=210;c.timings.hsync_pulse_width=30;c.timings.hsync_back_porch=16;
  c.timings.vsync_front_porch=22;c.timings.vsync_pulse_width=13;c.timings.vsync_back_porch=10;
#else
  c.timings.hsync_front_porch=8;c.timings.hsync_pulse_width=4;c.timings.hsync_back_porch=8;
  c.timings.vsync_front_porch=8;c.timings.vsync_pulse_width=4;c.timings.vsync_back_porch=8;
#endif
  c.timings.flags.hsync_idle_low=true;c.timings.flags.vsync_idle_low=true;
#elif defined(EKRAN_5INCH)
  // Guition JC8048W550: preserve its verified wiring and 16 MHz timing.
  c.hsync_gpio_num=39;c.vsync_gpio_num=41;
  c.de_gpio_num=40;c.pclk_gpio_num=42;c.disp_gpio_num=-1;
  const int pins[16]={8,3,46,9,1, 5,6,7,15,16,4, 45,48,47,21,14};
  memcpy(c.data_gpio_nums,pins,sizeof(pins));
  // Lower clocks can put this panel into a white/color-cycle failure state.
  c.timings.pclk_hz=16000000;
  c.timings.h_res=PANEL_WIDTH;c.timings.v_res=PANEL_HEIGHT;
  c.timings.hsync_front_porch=10;c.timings.hsync_pulse_width=4;c.timings.hsync_back_porch=40;
  c.timings.vsync_front_porch=8;c.timings.vsync_pulse_width=8;c.timings.vsync_back_porch=8;
  // Arduino_ESP32RGBPanel maps polarity=0 to idle_low=1.
  // Preserve the working Guition sync pulse polarity, not the zeroed IDF default.
  c.timings.flags.hsync_idle_low=true;
  c.timings.flags.vsync_idle_low=true;
#else
  c.hsync_gpio_num = 39; c.vsync_gpio_num = 40;
  c.de_gpio_num = 41; c.pclk_gpio_num = 42; c.disp_gpio_num = -1;
  const int pins[16] = {15,7,6,5,4, 9,46,3,8,16,1, 14,21,47,48,45};
  memcpy(c.data_gpio_nums, pins, sizeof(pins));
  c.timings.pclk_hz = 24000000;
  c.timings.h_res = PANEL_WIDTH; c.timings.v_res = PANEL_HEIGHT;
  c.timings.hsync_front_porch = 210; c.timings.hsync_pulse_width = 30; c.timings.hsync_back_porch = 16;
  c.timings.vsync_front_porch = 22; c.timings.vsync_pulse_width = 13; c.timings.vsync_back_porch = 10;
#endif
  c.timings.flags.pclk_active_neg = true;
#ifdef DECK_UHD
  c.timings.flags.hsync_idle_low=false;c.timings.flags.vsync_idle_low=false;
#endif
#ifdef DECK_GUITION
  c.timings.flags.pclk_active_neg = false;
#endif
  c.flags.fb_in_psram = true;
  Serial.printf("[rgb-sync] H-idle-low=%u V-idle-low=%u PCLK-neg=%u\n",c.timings.flags.hsync_idle_low,c.timings.flags.vsync_idle_low,c.timings.flags.pclk_active_neg);
  // Keep the RGB ISR with the render task: core 0 services Wi-Fi/ESP-NOW.
  ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&c, &deck_panel));
  esp_lcd_rgb_panel_event_callbacks_t callbacks = {};
  callbacks.on_frame_buf_complete = deck_frame_done;
  callbacks.on_vsync = deck_vsync_done;
  ESP_ERROR_CHECK(esp_lcd_rgb_panel_register_event_callbacks(deck_panel, &callbacks, nullptr));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(deck_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(deck_panel));
  void *a = nullptr, *b = nullptr;
  ESP_ERROR_CHECK(esp_lcd_rgb_panel_get_frame_buffer(deck_panel, 2, &a, &b));
  memset(a, 0, PANEL_WIDTH * PANEL_HEIGHT * 2);
  memset(b, 0, PANEL_WIDTH * PANEL_HEIGHT * 2);
  lv_display_t *d = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
  lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
  deck_fbs[0]=static_cast<uint16_t *>(a);deck_fbs[1]=static_cast<uint16_t *>(b);
  size_t draw_bytes=SCREEN_WIDTH*20*2;
#if defined(DECK_UHD) || defined(EKRAN_5INCH)
  draw_bytes=SCREEN_WIDTH*10*2;
#endif
  void *draw=heap_caps_malloc(draw_bytes,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
  if(!draw) {draw_bytes=SCREEN_WIDTH*10*2;draw=heap_caps_malloc(draw_bytes,MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);}
  assert(draw);
  deck_partial_buffer=draw;deck_partial_bytes=draw_bytes;
#ifdef EKRAN_5INCH
  // Render into the retired framebuffer directly. LVGL synchronizes damage
  // after frame completion, avoiding the extra SRAM-to-PSRAM copy per flush.
  deck_direct_mode=true;
  lv_display_set_buffers(d,deck_fbs[deck_back],deck_fbs[deck_back^1],PANEL_WIDTH*PANEL_HEIGHT*2,LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(d,deck_rgb_flush_direct);
#else
  lv_display_set_buffers(d,draw,nullptr,draw_bytes,LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(d, deck_rgb_flush);
#endif
  lv_timer_set_period(lv_display_get_refr_timer(d), 5);
  lv_timer_set_period(lv_anim_get_timer(), 5);
  Serial.printf("[rgb] %luMHz, double framebuffer, 20-line bounce, SRAM partial RGB565; draw_bytes=%u internal free=%u PSRAM=%u\n", (unsigned long)(c.timings.pclk_hz/1000000), (unsigned)draw_bytes, ESP.getFreeHeap(), ESP.getFreePsram());
  Serial.printf("[render] %s\n",deck_direct_mode?"DIRECT":"SRAM PARTIAL");
  return d;
}
#endif
static void deck_rgb_stats() {
  static uint32_t last = 0, scans = 0, frames = 0, times = 0, vsyncs = 0;
  uint32_t now = millis();
  if (now - last < 5000) return;
  uint32_t count = deck_draw_frames - frames;
  Serial.printf("[perf] scan=%.1f Hz draw=%.1f fps flush_avg=%.1fms max=%.1fms heap=%u min=%u\n",
    (deck_scan_frames-scans)*1000.0/(now-last), count*1000.0/(now-last),
    count ? (deck_flush_us-times)/1000.0/count : 0.0, deck_flush_max/1000.0, ESP.getFreeHeap(), ESP.getMinFreeHeap());
  last=now; scans=deck_scan_frames; frames=deck_draw_frames; times=deck_flush_us; deck_flush_max=0;
  Serial.printf("[rgb-health] vsync=%lu frame-complete=%lu mode=%s\n",(unsigned long)(deck_vsync_frames-vsyncs),(unsigned long)deck_scan_frames,deck_direct_mode?"DIRECT":"PARTIAL");
  vsyncs=deck_vsync_frames;
#ifdef EKRAN_5INCH
  uint32_t vs=0,mn=0,mx=0,late=0;
  rgb44_stats(deck_small_panel,&vs,&mn,&mx,&late);
  Serial.printf("[rgb44] frames=%lu period=%lu..%lu us dma_late=%lu\n",(unsigned long)vs,(unsigned long)mn,(unsigned long)mx,(unsigned long)late);
#endif
}

static lv_obj_t *deck_bench = nullptr, *deck_fps_label = nullptr;
static lv_timer_t *deck_bench_timer = nullptr;
static bool deck_colors_logged=false;
static void deck_fps_tick(lv_timer_t *) {
  static uint32_t t=0,f=0,sc=0;
  uint32_t now=millis();
  if(t && deck_fps_label) {
    uint32_t fps10=(deck_draw_frames-f)*10000/(now-t);
    uint32_t hz10=(deck_scan_frames-sc)*10000/(now-t);
    lv_label_set_text_fmt(deck_fps_label,"DRAW %u.%u FPS | LCD %u.%u Hz",
      (unsigned)(fps10/10),(unsigned)(fps10%10),(unsigned)(hz10/10),(unsigned)(hz10%10));
  }
  t=now;f=deck_draw_frames;sc=deck_scan_frames;
  if(deck_bench) {
    lv_display_trigger_activity(nullptr);
    if(!deck_colors_logged) {
      uint16_t *front=deck_fbs[deck_back^1];
      Serial.printf("[colors] R=%04x G=%04x B=%04x W=%04x GRAY=%04x K=%04x\n",
        front[120*800+40],front[120*800+168],front[120*800+296],front[120*800+424],front[120*800+552],front[120*800+680]);
      deck_colors_logged=true;
    }
  }
}
static void deck_fps_show() {
  if(deck_fps_label) return;
  deck_fps_label=lv_label_create(lv_layer_sys());
  lv_obj_set_style_text_font(deck_fps_label,&lv_font_montserrat_20,0);
  lv_obj_set_style_text_color(deck_fps_label,lv_color_hex(0xffffff),0);
  lv_obj_set_style_bg_color(deck_fps_label,lv_color_hex(0x000000),0);
  lv_obj_set_style_bg_opa(deck_fps_label,LV_OPA_COVER,0);
  lv_obj_set_style_pad_all(deck_fps_label,4,0);
  lv_label_set_text(deck_fps_label,"Measuring FPS...");
  lv_obj_align(deck_fps_label,LV_ALIGN_TOP_RIGHT,-4,4);
  lv_timer_create(deck_fps_tick,1000,nullptr);
}
static void deck_bench_x(void *obj, int32_t x) { lv_obj_set_x((lv_obj_t *)obj, x); }
static void deck_bench_close() {
  if(deck_bench) {lv_obj_delete(deck_bench);deck_bench=nullptr;}
  if(deck_bench_timer) {lv_timer_delete(deck_bench_timer);deck_bench_timer=nullptr;}
  Serial.println("[bench] finished; FPS overlay remains for interaction test");
}
static void deck_bench_end(lv_timer_t *) { deck_bench_close(); }
static void deck_bench_close_event(lv_event_t *) { deck_bench_close(); }
static void deck_rgb_benchmark() {
  if(deck_bench) return;
  deck_colors_logged=false;
  lv_display_trigger_activity(nullptr);
  deck_fps_show();
  deck_bench=lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(deck_bench);
  lv_obj_set_size(deck_bench,800,480);lv_obj_set_pos(deck_bench,0,0);
  lv_obj_set_style_bg_color(deck_bench,lv_color_hex(0x000000),0);
  lv_obj_set_style_bg_opa(deck_bench,LV_OPA_COVER,0);
  lv_obj_remove_flag(deck_bench,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(deck_bench,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *title=lv_label_create(deck_bench);
  lv_obj_set_style_text_font(title,&lv_font_montserrat_28,0);
  lv_obj_set_style_text_color(title,lv_color_hex(0xffffff),0);
  lv_label_set_text(title,"RGB / MOTION TEST");lv_obj_set_pos(title,20,48);
  const uint32_t colors[]={0xff0000,0x00ff00,0x0000ff,0xffffff,0x808080,0x000000};
  const char *names[]={"RED","GREEN","BLUE","WHITE","GRAY","BLACK"};
  for(int i=0;i<6;i++) {
    lv_obj_t *r=lv_obj_create(deck_bench);lv_obj_remove_style_all(r);
    lv_obj_set_size(r,120,130);lv_obj_set_pos(r,20+i*128,100);
    lv_obj_set_style_bg_color(r,lv_color_hex(colors[i]),0);lv_obj_set_style_bg_opa(r,255,0);
    lv_obj_t *l=lv_label_create(deck_bench);lv_label_set_text(l,names[i]);
    lv_obj_set_style_text_font(l,&lv_font_montserrat_20,0);lv_obj_set_style_text_color(l,lv_color_hex(0xffffff),0);
    lv_obj_set_pos(l,30+i*128,240);
  }
  lv_obj_t *r=lv_obj_create(deck_bench);lv_obj_remove_style_all(r);lv_obj_set_size(r,100,70);lv_obj_set_y(r,300);
  lv_obj_set_style_bg_color(r,lv_color_hex(0xffb020),0);lv_obj_set_style_bg_opa(r,255,0);
  lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,r);lv_anim_set_values(&a,20,680);
  lv_anim_set_duration(&a,1000);lv_anim_set_playback_duration(&a,1000);
  lv_anim_set_repeat_count(&a,LV_ANIM_REPEAT_INFINITE);lv_anim_set_exec_cb(&a,deck_bench_x);lv_anim_start(&a);
  lv_obj_t *close=lv_button_create(deck_bench);lv_obj_set_size(close,180,48);lv_obj_set_pos(close,600,410);
  lv_obj_add_event_cb(close,deck_bench_close_event,LV_EVENT_CLICKED,nullptr);
  lv_obj_t *txt=lv_label_create(close);lv_label_set_text(txt,"CLOSE TEST");lv_obj_center(txt);
  deck_bench_timer=lv_timer_create(deck_bench_end,60000,nullptr);
  Serial.println("[bench] 60s full-screen colors, motion and live FPS");
}
