#pragma once
#include "rgb44.h"
#include <esp_cache.h>

static rgb44_handle_t deck_small_panel;
static void IRAM_ATTR deck_small_vsync(void *) {
  ++deck_scan_frames;
  ++deck_vsync_frames;
}
static void deck_rgb_restart() {
  // The one-shot DMA chain and LCD FIFO restart together at every frame boundary.
}
static void deck_rgb_flush_direct(lv_display_t *d,const lv_area_t *,uint8_t *pixels) {
  if(lv_display_flush_is_last(d)) {
    uint64_t started=esp_timer_get_time();
    // EDMA reads physical PSRAM; small dirty regions must be written back too.
    ESP_ERROR_CHECK(esp_cache_msync(pixels,PANEL_WIDTH*PANEL_HEIGHT*2,
      ESP_CACHE_MSYNC_FLAG_DIR_C2M|ESP_CACHE_MSYNC_FLAG_UNALIGNED));
    if(!rgb44_show_fb(deck_small_panel,pixels) || !rgb44_wait_swap(deck_small_panel,250)) {
      Serial.println("[rgb44] framebuffer swap timeout");
      ESP.restart();
    }
    deck_back=(pixels==reinterpret_cast<uint8_t *>(deck_fbs[0]))?1:0;
    uint32_t us=esp_timer_get_time()-started;
    deck_flush_us+=us;if(us>deck_flush_max)deck_flush_max=us;++deck_draw_frames;
  }
  lv_display_flush_ready(d);
}
static void deck_render_mode(bool direct) {
  Serial.println(direct?"[render] RGB44 DIRECT":"[render] RGB44 requires DIRECT; unchanged");
}
static lv_display_t *deck_rgb_begin() {
  rgb44_config_t c={};
  c.timing.pclk_hz=16000000;c.timing.h_res=PANEL_WIDTH;c.timing.v_res=PANEL_HEIGHT;
  // Preserve the panel timings that restored Home on dev5.
  c.timing.hsync_front_porch=10;c.timing.hsync_pulse_width=4;c.timing.hsync_back_porch=40;
  c.timing.vsync_front_porch=8;c.timing.vsync_pulse_width=8;c.timing.vsync_back_porch=8;
  c.timing.flags.hsync_idle_low=true;c.timing.flags.vsync_idle_low=true;
  c.timing.flags.pclk_active_neg=true;
  const int pins[16]={8,3,46,9,1,5,6,7,15,16,4,45,48,47,21,14};
  memcpy(c.data_gpio_nums,pins,sizeof(pins));
  c.hsync_gpio_num=39;c.vsync_gpio_num=41;c.de_gpio_num=40;c.pclk_gpio_num=42;c.disp_gpio_num=-1;
  c.fb_in_psram=true;c.double_fb=true;c.on_vsync=deck_small_vsync;
  ESP_ERROR_CHECK(rgb44_new(&c,&deck_small_panel));
  deck_fbs[0]=static_cast<uint16_t *>(rgb44_fb(deck_small_panel,0));
  deck_fbs[1]=static_cast<uint16_t *>(rgb44_fb(deck_small_panel,1));
  deck_back=1;deck_direct_mode=true;
  lv_display_t *d=lv_display_create(SCREEN_WIDTH,SCREEN_HEIGHT);
  lv_display_set_color_format(d,LV_COLOR_FORMAT_RGB565);
  // First render goes to fb1; fb0 is already scanning a black frame.
  lv_display_set_buffers(d,deck_fbs[1],deck_fbs[0],PANEL_WIDTH*PANEL_HEIGHT*2,LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(d,deck_rgb_flush_direct);
  lv_timer_set_period(lv_display_get_refr_timer(d),5);
  lv_timer_set_period(lv_anim_get_timer(),5);
  Serial.printf("[rgb44] 16MHz one-shot DMA, VSYNC swap, DIRECT double framebuffer; internal=%u PSRAM=%u\n",ESP.getFreeHeap(),ESP.getFreePsram());
  return d;
}
