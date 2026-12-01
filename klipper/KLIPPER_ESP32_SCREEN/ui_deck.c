/*******************************************************************************
 * ui_deck.c — El yazimi LVGL9 arayuzu. EEZ Studio yok; her sey burada.
 * Tasarim referansi: deck_demo.html (800x480) — birebir uygulandi.
 *   topbar 800x46 / body 800x386 @y46 / nav 800x48 @y432
 ******************************************************************************/
#include "ui_deck.h"
#include <misc/cache/instance/lv_image_cache.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include <math.h>
#ifdef ESP_PLATFORM
#include <esp_heap_caps.h>
#endif

/* Avoid invalidating unchanged local colors on periodic telemetry updates. */
static void deck_style_bg_color(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector) {
    lv_style_value_t previous;
    if (lv_obj_get_local_style_prop(obj, LV_STYLE_BG_COLOR, &previous, selector) == LV_STYLE_RES_FOUND &&
        lv_color_eq(previous.color, color)) return;
    lv_obj_set_style_bg_color(obj, color, selector);
}
static void deck_style_text_color(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector) {
    lv_style_value_t previous;
    if (lv_obj_get_local_style_prop(obj, LV_STYLE_TEXT_COLOR, &previous, selector) == LV_STYLE_RES_FOUND &&
        lv_color_eq(previous.color, color)) return;
    lv_obj_set_style_text_color(obj, color, selector);
}
static void deck_style_border_color(lv_obj_t *obj, lv_color_t color, lv_style_selector_t selector) {
    lv_style_value_t previous;
    if (lv_obj_get_local_style_prop(obj, LV_STYLE_BORDER_COLOR, &previous, selector) == LV_STYLE_RES_FOUND &&
        lv_color_eq(previous.color, color)) return;
    lv_obj_set_style_border_color(obj, color, selector);
}


/* strlcpy hem ESP32 newlib'te hem modern glibc'te mevcut */

/* ============================ PALET / TEMA ============================ */
typedef struct {
    uint32_t bg, card, card2, chip, line, ink, muted, accent, accent2;
    uint32_t good, bad, bar, track, field, sel, heroA, heroB, navon;
    uint32_t warn_bd, warn_tx, dang_bd, dang_tx, on_bg, on_bd, on_tx;
    /* demo ek slotlari: soluk metin + nozzle/bed/chamber/fan vurgu renkleri */
    uint32_t dim, noz, bed, cha, fan;
} pal_t;

/* 15 tema — deck_demo.html paletlerinden uretildi (hepsi koyu).
 * 1 no'lu "Ozanlab Amber" eski PAL_DARK'tir (TN panelde kanitli kontrast). */
static const pal_t PALS[UI_THEME_N] = {
    { /* 0 Voron Red */
      .bg=0x0a0a0c,.card=0x161619,.card2=0x1e1e22,.chip=0x26262b,.line=0x2e2e34,
      .ink=0xf2f2f4,.muted=0x93939c,.accent=0xed1c24,.accent2=0xd0d0d6,
      .good=0x3ecf6a,.bad=0xff6b6b,.bar=0x050506,.track=0x030304,.field=0x101013,
      .sel=0x2c1013,.heroA=0x1b1b1f,.heroB=0x161619,.navon=0x2a181b,
      .warn_bd=0x674914,.warn_tx=0xfdba40,.dang_bd=0x6c3132,.dang_tx=0xff9090,
      .on_bg=0x363638,.on_bd=0xd0d0d6,.on_tx=0xd7d7dc,
      .dim=0x6a6a73,.noz=0xed1c24,.bed=0xff9f1c,.cha=0x66d9e8,.fan=0x9aa7ff },
    { /* 1 Ozanlab Amber — deck_demo.html "amber" paleti birebir */
      .bg=0x0d0f12,.card=0x161a1f,.card2=0x1d222a,.chip=0x252b34,.line=0x2b323c,
      .ink=0xeef2f6,.muted=0x8d97a3,.accent=0xffb020,.accent2=0x7cc4ff,
      .good=0x4cd97b,.bad=0xff6b6b,.bar=0x090b0e,.track=0x050609,.field=0x11151a,
      .sel=0x33280d,.heroA=0x1b1f25,.heroB=0x161a1f,.navon=0x30280f,
      .warn_bd=0x6b4d14,.warn_tx=0xfdba40,.dang_bd=0x6c3332,.dang_tx=0xff9090,
      .on_bg=0x2f3540,.on_bd=0x7cc4ff,.on_tx=0x9fd4ff,
      .dim=0x69727d,.noz=0xffb020,.bed=0xff7a45,.cha=0x66d9e8,.fan=0x7cc4ff },
    { /* 2 RatRig Green */
      .bg=0x0b0e0c,.card=0x141a16,.card2=0x1b231d,.chip=0x232c25,.line=0x2a352c,
      .ink=0xeef4ef,.muted=0x8ba392,.accent=0x4ade80,.accent2=0xcfe8d6,
      .good=0x4ade80,.bad=0xff7676,.bar=0x070a08,.track=0x040605,.field=0x0f1410,
      .sel=0x123020,.heroA=0x19201b,.heroB=0x141a16,.navon=0x182f22,
      .warn_bd=0x684c14,.warn_tx=0xfcba3f,.dang_bd=0x6d3836,.dang_tx=0xff9898,
      .on_bg=0x363e38,.on_bd=0xcfe8d6,.on_tx=0xd6ebdc,
      .dim=0x66796b,.noz=0x4ade80,.bed=0xffb020,.cha=0x66d9e8,.fan=0x9ad2ff },
    { /* 3 Nord Ice */
      .bg=0x0f131a,.card=0x181e27,.card2=0x202836,.chip=0x28313f,.line=0x2f3a4a,
      .ink=0xe8eef7,.muted=0x8b9ab0,.accent=0x88c0d0,.accent2=0xb48ead,
      .good=0xa3be8c,.bad=0xbf616a,.bar=0x0a0e14,.track=0x06080c,.field=0x121820,
      .sel=0x16303a,.heroA=0x1d2531,.heroB=0x181e27,.navon=0x1c303c,
      .warn_bd=0x6a4f1c,.warn_tx=0xfcb940,.dang_bd=0x55323a,.dang_tx=0xcf898f,
      .on_bg=0x332e3a,.on_bd=0xb48ead,.on_tx=0xbf9fb9,
      .dim=0x66748a,.noz=0xe5a663,.bed=0xbf616a,.cha=0x88c0d0,.fan=0x8fbcbb },
    { /* 4 Mono Grey */
      .bg=0x0c0c0d,.card=0x151516,.card2=0x1d1d1f,.chip=0x252527,.line=0x2e2e31,
      .ink=0xf0f0f2,.muted=0x93939a,.accent=0xe6e6ea,.accent2=0x9a9aa2,
      .good=0x7fd18f,.bad=0xe08585,.bar=0x060607,.track=0x040404,.field=0x101011,
      .sel=0x2a2a2e,.heroA=0x1a1a1c,.heroB=0x151516,.navon=0x28282c,
      .warn_bd=0x684a14,.warn_tx=0xfdba40,.dang_bd=0x613c3d,.dang_tx=0xe8a4a4,
      .on_bg=0x2b2b2e,.on_bd=0x9a9aa2,.on_tx=0xa9a9b0,
      .dim=0x6b6b72,.noz=0xe6e6ea,.bed=0xb9b9c0,.cha=0x8c8c95,.fan=0xa6a6ae },
    { /* 5 Prusa Orange */
      .bg=0x100d0b,.card=0x1a1512,.card2=0x221c17,.chip=0x2b241d,.line=0x332a22,
      .ink=0xf4f0ec,.muted=0xa0958a,.accent=0xfa6831,.accent2=0xffc9a3,
      .good=0x4cd97b,.bad=0xff6b6b,.bar=0x0a0806,.track=0x060504,.field=0x14100d,
      .sel=0x33200f,.heroA=0x1f1a15,.heroB=0x1a1512,.navon=0x302114,
      .warn_bd=0x6b4b13,.warn_tx=0xfdba3f,.dang_bd=0x703331,.dang_tx=0xff9090,
      .on_bg=0x45362c,.on_bd=0xffc9a3,.on_tx=0xffd1b1,
      .dim=0x75695e,.noz=0xfa6831,.bed=0xffb020,.cha=0x66d9e8,.fan=0x8ab4ff },
    { /* 6 Teal Lab */
      .bg=0x0a0f0e,.card=0x121a18,.card2=0x182220,.chip=0x202b29,.line=0x273432,
      .ink=0xecf4f2,.muted=0x8ba39e,.accent=0x2dd4bf,.accent2=0x99f6e4,
      .good=0x4ade80,.bad=0xff6b6b,.bar=0x060a09,.track=0x040605,.field=0x0e1413,
      .sel=0x0f2f2a,.heroA=0x161f1d,.heroB=0x121a18,.navon=0x152e2a,
      .warn_bd=0x674c15,.warn_tx=0xfcba40,.dang_bd=0x6c3433,.dang_tx=0xff9090,
      .on_bg=0x29423d,.on_bd=0x99f6e4,.on_tx=0xa8f7e8,
      .dim=0x647672,.noz=0x2dd4bf,.bed=0xffb020,.cha=0x7cc4ff,.fan=0x94a3ff },
    { /* 7 Deep Ocean */
      .bg=0x0a0e14,.card=0x131a24,.card2=0x1a222e,.chip=0x222c3a,.line=0x2a3546,
      .ink=0xecf2f8,.muted=0x8fa0b4,.accent=0x38bdf8,.accent2=0xbae6fd,
      .good=0x4ade80,.bad=0xff6b6b,.bar=0x060a0f,.track=0x040609,.field=0x0e141c,
      .sel=0x0f2740,.heroA=0x181f2b,.heroB=0x131a24,.navon=0x16293e,
      .warn_bd=0x674c19,.warn_tx=0xfcba40,.dang_bd=0x6c3337,.dang_tx=0xff9090,
      .on_bg=0x313e47,.on_bd=0xbae6fd,.on_tx=0xc4eafd,
      .dim=0x67788c,.noz=0x38bdf8,.bed=0xfb923c,.cha=0xa5b4fc,.fan=0x7dd3fc },
    { /* 8 Royal Indigo */
      .bg=0x0c0d15,.card=0x151726,.card2=0x1c1f30,.chip=0x252940,.line=0x2d324c,
      .ink=0xeef0f8,.muted=0x939ab4,.accent=0x818cf8,.accent2=0xc7d2fe,
      .good=0x4ade80,.bad=0xff6b6b,.bar=0x07080f,.track=0x040509,.field=0x10121c,
      .sel=0x1c2045,.heroA=0x1a1c2d,.heroB=0x151726,.navon=0x1f2343,
      .warn_bd=0x684b19,.warn_tx=0xfcba40,.dang_bd=0x6d3337,.dang_tx=0xff9090,
      .on_bg=0x353848,.on_bd=0xc7d2fe,.on_tx=0xcfd9fe,
      .dim=0x6b7290,.noz=0x818cf8,.bed=0xfb923c,.cha=0x67e8f9,.fan=0xa5b4fc },
    { /* 9 Ultra Violet */
      .bg=0x0e0c14,.card=0x171322,.card2=0x1e1a2c,.chip=0x272238,.line=0x2f2a44,
      .ink=0xf0edf8,.muted=0x9c93b4,.accent=0xa78bfa,.accent2=0xddd6fe,
      .good=0x4ade80,.bad=0xff6b6b,.bar=0x08070d,.track=0x050408,.field=0x120f1b,
      .sel=0x2a1f45,.heroA=0x1c1829,.heroB=0x171322,.navon=0x292040,
      .warn_bd=0x6a4a19,.warn_tx=0xfdb940,.dang_bd=0x6e3237,.dang_tx=0xff9090,
      .on_bg=0x3c3847,.on_bd=0xddd6fe,.on_tx=0xe2dcfe,
      .dim=0x726b8c,.noz=0xa78bfa,.bed=0xffb020,.cha=0x67e8f9,.fan=0xc4b5fd },
    { /* 10 Magenta Punch */
      .bg=0x120c13,.card=0x1d1420,.card2=0x251a29,.chip=0x2f2234,.line=0x382a3e,
      .ink=0xf6eef8,.muted=0xab93b0,.accent=0xe879f9,.accent2=0xf5d0fe,
      .good=0x4ade80,.bad=0xff7676,.bar=0x0b070c,.track=0x070407,.field=0x150f17,
      .sel=0x3a1740,.heroA=0x221826,.heroB=0x1d1420,.navon=0x361b3c,
      .warn_bd=0x6c4a18,.warn_tx=0xfeb940,.dang_bd=0x71363b,.dang_tx=0xff9898,
      .on_bg=0x443747,.on_bd=0xf5d0fe,.on_tx=0xf7d7fe,
      .dim=0x7d6b82,.noz=0xe879f9,.bed=0xfb923c,.cha=0x67e8f9,.fan=0xd8b4fe },
    { /* 11 Rose Quartz */
      .bg=0x120c0e,.card=0x1d1418,.card2=0x261a1f,.chip=0x302227,.line=0x392a30,
      .ink=0xf8eef1,.muted=0xb0939c,.accent=0xfb7185,.accent2=0xfecdd3,
      .good=0x4ade80,.bad=0xff6b6b,.bar=0x0b0708,.track=0x070405,.field=0x150f11,
      .sel=0x401722,.heroA=0x23181d,.heroB=0x1d1418,.navon=0x3a1b24,
      .warn_bd=0x6c4a15,.warn_tx=0xfeb93f,.dang_bd=0x713233,.dang_tx=0xff9090,
      .on_bg=0x463639,.on_bd=0xfecdd3,.on_tx=0xfed5da,
      .dim=0x826b73,.noz=0xfb7185,.bed=0xffb020,.cha=0x67e8f9,.fan=0xa5b4fc },
    { /* 12 Acid Lime */
      .bg=0x0d100a,.card=0x161c11,.card2=0x1d2417,.chip=0x262e1e,.line=0x2e3826,
      .ink=0xf1f5ec,.muted=0x9aa78e,.accent=0xa3e635,.accent2=0xd9f99d,
      .good=0xa3e635,.bad=0xff6b6b,.bar=0x080a06,.track=0x050604,.field=0x10140c,
      .sel=0x29350e,.heroA=0x1b2115,.heroB=0x161c11,.navon=0x283314,
      .warn_bd=0x694d12,.warn_tx=0xfdba3f,.dang_bd=0x6e3431,.dang_tx=0xff9090,
      .on_bg=0x3a432a,.on_bd=0xd9f99d,.on_tx=0xdffaac,
      .dim=0x707c65,.noz=0xa3e635,.bed=0xfb923c,.cha=0x66d9e8,.fan=0x86efac },
    { /* 13 Gold Leaf */
      .bg=0x100f0a,.card=0x1a1811,.card2=0x221f16,.chip=0x2c281c,.line=0x343023,
      .ink=0xf5f3ea,.muted=0xa49d88,.accent=0xfacc15,.accent2=0xfef08a,
      .good=0x4ade80,.bad=0xff6b6b,.bar=0x0a0906,.track=0x060504,.field=0x13120c,
      .sel=0x37300b,.heroA=0x1f1d14,.heroB=0x1a1811,.navon=0x332d11,
      .warn_bd=0x6b4c12,.warn_tx=0xfbd950,.dang_bd=0x703431,.dang_tx=0xff9090,
      .on_bg=0x444126,.on_bd=0xfef08a,.on_tx=0xfef29c,
      .dim=0x78725f,.noz=0xfacc15,.bed=0xfb923c,.cha=0x66d9e8,.fan=0x93c5fd },
    { /* 14 Copper Shop */
      .bg=0x0f0d0b,.card=0x191512,.card2=0x211b17,.chip=0x2a231e,.line=0x322a24,
      .ink=0xf4f0ed,.muted=0xa29689,.accent=0xe08856,.accent2=0xf2c4a8,
      .good=0x4cd97b,.bad=0xff6b6b,.bar=0x090806,.track=0x050504,.field=0x120f0d,
      .sel=0x35200f,.heroA=0x1e1915,.heroB=0x191512,.navon=0x312114,
      .warn_bd=0x6a4b13,.warn_tx=0xfdba3f,.dang_bd=0x6f3331,.dang_tx=0xff9090,
      .on_bg=0x41352e,.on_bd=0xf2c4a8,.on_tx=0xf4cdb5,
      .dim=0x77695d,.noz=0xe08856,.bed=0xffb020,.cha=0x66d9e8,.fan=0x8ab4ff },
    { /* 15 Voyager — Voyager UI "Carbon" tokens: soft graphite surfaces with a
       * touch of blue, warm off-white ink, #ff6b1a accent, category tints
       * (heat / cool / sense) for the heater and fan readouts. */
      .bg=0x16181c,.card=0x1e2126,.card2=0x282c32,.chip=0x31363d,.line=0x2c3037,
      .ink=0xecebe7,.muted=0xa8acb4,.accent=0xff6b1a,.accent2=0x6fb0ec,
      .good=0x56d39a,.bad=0xf06a6a,.bar=0x0d0e11,.track=0x0a0b0d,.field=0x15171a,
      .sel=0x3a2416,.heroA=0x22252b,.heroB=0x1e2126,.navon=0x36210f,
      .warn_bd=0x5c4b22,.warn_tx=0xf2c35b,.dang_bd=0x5e2c2c,.dang_tx=0xf06a6a,
      .on_bg=0x1b2723,.on_bd=0x56d39a,.on_tx=0x6fd6a6,
      .dim=0x6c727c,.noz=0xff9a62,.bed=0xf2c35b,.cha=0x7fbbee,.fan=0x6fd6a6 },
};
static const char THEME_NAMES[] =
    "Voron Red\nOzanlab Amber\nRatRig Green\nNord Ice\nMono Grey\n"
    "Prusa Orange\nTeal Lab\nDeep Ocean\nRoyal Indigo\nUltra Violet\n"
    "Magenta Punch\nRose Quartz\nAcid Lime\nGold Leaf\nCopper Shop\nVoyager";
static const pal_t *P = &PALS[1];   /* varsayilan tema: Ozanlab Amber */

#define C(x) lv_color_hex(P->x)

/* ============================ MODEL ============================ */
#define MAX_MACROS 96
#define MAX_FILES  200
#define CON_MAX    30
#define MAX_QUEUE  12

/* sicaklik grafigi: son 10 dk, 60 nokta (10 sn/nokta) */
#define TG_N 60

/* toplam sensor kanali: 6 sabit isitici/sensor + serbest [temperature_sensor]
 * nesneleri. Grafik ve kart listesi ayni indekslemeyi kullanir:
 *   0..UI_HEAT_N-1        -> M.heat_cur[k]
 *   UI_HEAT_N..SENS_N-1   -> M.xtra_v[k - UI_HEAT_N]                     */
#define SENS_N (UI_HEAT_N + UI_XTRA_MAX)

typedef struct {
    bool link;
    /* hub'in canlilik bayragi ('bridge'): true = hub Klipper'dan haber
     * alamiyor, elimizdeki tum degerler bayat. Baslangicta false, cunku
     * anahtar hic gelmediyse "kopru oldu" demek de yalan olur. */
    bool bridge_dn;
    bool pair_ok;        /* radyo anahtari var mi (ESP-NOW v2) */
    char pair_fp[12];    /* anahtar parmak izi, 8 hex; anahtar degil */
    char pname[24];
    bool printing, paused;
    int  prog;
    char fname[72];
    int  layer_c, layer_m;
    char tleft[36];
    char pstate[14];
    int  rssi_dbm;
    bool rssi_valid;
    int  speed, flow;
    int  heat_cur[UI_HEAT_N], heat_tgt[UI_HEAT_N];
    bool heat_has[UI_HEAT_N], heat_seen[UI_HEAT_N];
    /* ek [temperature_sensor] nesneleri (bridge 'temp.<Ad>' olarak yayinlar) */
    int  nxtra;
    char xtra_nm[UI_XTRA_MAX][20];   /* "MCU", "PI CPU", "DRIVER Z" ...    */
    char xtra_sh[UI_XTRA_MAX][6];    /* legend kisaltmasi: "MCU","PI"...   */
    int  xtra_v[UI_XTRA_MAX];
    int  fan[UI_FAN_N];
    char fan_names[UI_FAN_N][64];
    float px, py, pz;
    int  zoff_um;              /* z-offset, mikron (karsilastirma icin) */
    bool led_on, sfs_on;

    /* --- HUBS sayfasi: statusled node'unun canli durumu (led.* anahtarlari,
     * esp_led.py yayinliyor; ekran zaten "led.*" desenine abone) --- */
    char hled_st[16];      /* kural adi: idle/printing/heating/... */
    char hled_fx[16];      /* solid/pulse/bar/chase/blink/off/...  */
    char hled_rgb[16];     /* "r,g,b"                              */
    int  hled_b;           /* 0..255 parlaklik (0 = kapali)        */
    int  hled_last_b;      /* ON basildiginda geri yuklenecek deger */

    char (*macros)[128]; int nmac; bool mac_loading;
    uint8_t mac_fav[MAX_MACROS], mac_hid[MAX_MACROS];   /* demo: yildiz/gizle */
    char (*files)[512];   int nfil; bool fil_loading;
    char objs[24][48]; uint8_t objflag[24]; int nobj; bool obj_loading;
    int16_t obj_poly[24][12][2]; uint8_t obj_np[24];   /* ustten gorunum */
    int bed_w, bed_h;
    char clock[8];
    int  saver_on;
    int  lock_on;              /* slide-to-unlock kilidi acik mi */
    int  invz;                 /* 1 = bed moves in Z (Voyager "Invert Z") */

    int theme;                 /* 0..14 */
    int bright;                /* 10..100 */
    uint16_t scroff_idx, dsleep_idx;

    float move_step;           /* mm */
    int   ext_amount;          /* mm */
    int   ext_speed;           /* mm/s */

    /* baglanti yontemi + wifi ayarlari (Settings > WiFi Setup) */
    int  conn_mode;                 /* 0 = ESP-NOW hub, 1 = WiFi/Moonraker */
    char w_ssid[33], w_pass[65], w_ip[40], w_api[48];
    int  w_port;
    char wnet_name[10][33]; int wnet_rssi[10]; uint8_t wnet_lock[10];
    int  wnet_n; bool w_scanning;
    char wtest[5][64]; int wtest_n;

    /* --- Pi'nin kendi agi (Health > QR kutusuna dokun -> PI NETWORK) ---
     * Klipper tarafindan 'net.*' anahtarlariyla yayinlanir. Ekranin kendi
     * WiFi ayarlariyla (w_ssid/w_pass) ILGISI YOKTUR.                    */
    char net_st[16];     /* "up" | "down" | "busy" | "" (bilinmiyor)     */
    char net_ssid[33];   /* bagli oldugu ag adi                          */
    char net_ip[24];     /* wlan0 IPv4                                   */
    char net_sig[8];     /* sinyal yuzdesi, sadece rakam ("72")          */
    char net_seq[12];    /* her agent kosusunda artan sayac (tazelik)    */
    uint32_t net_ts;     /* son 'net.*' guncellemesi (millis)            */
    uint32_t net_sent;   /* son komutu gonderdigimiz an (millis)         */

    /* --- print queue (hub RPC 'q') --- */
    char q_name[MAX_QUEUE][64];
    char q_meta[MAX_QUEUE][32];
    int  q_n; bool q_loading; int q_paused;
    char q_sum[48];

    /* --- sistem sagligi (hub RPC 'sys') --- */
    char hz_pi[5][24];    /* cpu temp, load, ram, disk, throttled */
    char hz_kl[5][24];    /* state, mcu load, awake, retransmit, total */
    char hz_ln[6][24];    /* rssi, lost, uptime, heap, pool, fw */
    char hz_host[40];

    /* --- endstop / probe (hub RPC 'es') --- */
    char es_v[6][20];     /* x,y,z,probe,sfs,accuracy */
    char es_when[12];

    /* --- pre-print ozeti --- */
    char pp_name[512];
    char pp_v[5][40];     /* sure, filament, katman, sicaklik, boyut */
    char pp_spool[40];
    int  pp_spool_left;
    int  pp_spool_g;      /* makarada kalan gram (-1 = bilinmiyor) */
    int  pp_need_g;       /* baskinin ihtiyaci (-1 = bilinmiyor)   */
    char pp_mod[32];      /* "modified 2 hours ago"                */
    uint32_t pp_col;      /* makara rengi (0 = yok)                */
    /* --- Spoolman makara listesi (ozellik 13) --- */
    int      nspool;
    int      spool_id[UI_SPOOL_MAX];
    char     spool_nm[UI_SPOOL_MAX][32];
    int      spool_gr[UI_SPOOL_MAX];      /* kalan gram, -1 bilinmiyor */
    uint32_t spool_cl[UI_SPOOL_MAX];
    int      spool_act;                   /* aktif makara id, -1 yok   */
    bool     spool_loading;

    /* --- sicaklik grafigi --- */
    int16_t tg[SENS_N][TG_N]; int tg_n;
    /* grafik seri gizleme maskesi: bit k = sensor k gizli (NVS "chartoff") */
    uint32_t chart_off;
} model_t;

static model_t M = {
    .pname = "Printer", .speed = 100, .flow = 100, .sfs_on = true,
    .bright = 100, .move_step = 10.0f, .ext_amount = 10, .ext_speed = 5,
    .tleft = "", .saver_on = 1, .lock_on = 1, .invz = 1, .theme = 1,   /* Ozanlab Amber */
    .w_ip = "", .w_port = 7125,
    .pp_spool_g = -1, .pp_need_g = -1,
    .hled_b = -1, .hled_last_b = 40,
};

/* ============================ WIDGET KAYDI ============================ */
enum { PG_HOME = 0, PG_MOVE, PG_TEMP, PG_MACRO, PG_FILES, PG_CON, PG_SET,
       PG_EXCL, PG_WIFI, PG_DIAG, PG_PREPRINT, PG_QUEUE, PG_HEALTH,
       PG_SPOOL, PG_HUB, PG_N };
static int cur_page = PG_HOME;

static lv_obj_t *scr;
static lv_obj_t *content;
static lv_obj_t *pages[PG_N];
static lv_obj_t *navbtn[7], *navlbl[7], *navico[7];

static lv_obj_t *tb_name, *tb_state;
static lv_obj_t *tb_sig[4];   /* GSM tarzi sinyal cubuklari */

/* home */
static lv_obj_t *h_hero, *h_idle, *h_tiles[5], *h_other_fans[2], *h_other_names[2];
static int h_layout_active = -1;
static lv_obj_t *h_file, *h_pct, *h_pct_sym, *h_bar, *h_meta_layer, *h_meta_left,
                *h_meta_fil, *h_meta_speed, *h_meta_flow,
                *h_pause, *h_pause_ic, *h_heat_v[3], *h_heat_sub[3],
                *h_sl_part, *h_sl_aux, *h_lb_part, *h_lb_aux,
                *h_led_badge, *h_sfs_badge, *h_sfs_btn, *h_led_btn, *h_zoff,
                *h_ex_name[3], *h_ex_val[3];
/* temp */
static lv_obj_t *t_val[SENS_N], *t_sub[SENS_N], *t_sl_part, *t_sl_aux,
                *t_lb_part, *t_lb_aux, *t_ch_cur, *t_chart, *t_tgt_ln;
static lv_chart_series_t *t_ser[SENS_N];
/* 6 kartin hangi sensoru gosterdigi + 6. karttaki "OTHER" metni */
static int       t_card_k[5];
static lv_obj_t *t_rest_l;
/* grafik legend'i: tiklanabilir, gizli olan uzeri cizili */
static lv_obj_t *t_leg_sw[SENS_N], *t_leg_tx[SENS_N];
static int       t_leg_k[SENS_N], t_leg_n;
/* spoolman sayfasi (PG_SPOOL) */
static lv_obj_t *spm_list;
static lv_obj_t *s_chip, *s_name, *s_vend, *s_gram, *s_bar, *s_pct_l,
                *s_need_l, *s_badge, *s_badge_l, *s_count;
/* move */
static lv_obj_t *m_pos[3], *m_stepb[5], *m_amtb[6], *m_spd_lbl, *m_zoff_lbl;
/* macros / files */
static lv_obj_t *mac_list, *mac_cnt, *fil_list;
static lv_obj_t *fil_ta, *fil_kb;
static char fil_filter[24];
static lv_obj_t *mac_tab[3], *mac_tab_lbl[3], *mac_edit_lbl, *mac_hint;
static lv_obj_t *mac_ta, *mac_kb;
static char mac_filter[24];
static int  mac_view = 0;      /* 0 all, 1 fav, 2 hidden */
static bool mac_edit = false;
/* console */
static lv_obj_t *con_log, *con_ta, *con_kb;
/* settings */
static lv_obj_t *s_br_sl, *s_br_lb, *s_dd_off, *s_dd_slp, *s_dd_th,
                *s_tg_sav, *s_tg_lock, *s_tg_invz, *s_conn_b[2], *s_wifi_b;
/* wifi setup */
static lv_obj_t *wf_list, *wf_ssid_ta, *wf_pass_ta, *wf_ip_ta, *wf_port_ta,
                *wf_api_ta, *wf_test_lbl, *wf_stat_lbl, *wf_scan_lbl, *wf_kb;
/* exclude */
static lv_obj_t *exl_list, *exl_cnt, *exl_hdr, *exl_bed_lbl, *exl_plate;
static lv_point_precise_t exl_pts[24][13];   /* olcekli poligonlar (+kapanis) */
static float exl_scale = 1.0f;
static int   exl_ox = 0, exl_oy = 0;         /* plate ici cizim ofseti */
/* preprint */
static lv_obj_t *pp_sw, *pp_spool_lbl, *pp_left_lbl, *pp_spool_bar,
                *pp_enough, *pp_mod_lbl;
/* queue / health / diag */
static lv_obj_t *q_list, *q_sum_lbl, *q_state_lbl, *q_cur_box,
                *q_cur_name, *q_cur_hint, *q_cur_bar, *q_cur_pct,
                *q_pause_lbl;
static lv_obj_t *hz_lbl_pi[5], *hz_lbl_kl[5], *hz_lbl_ln[6], *hz_lbl_host,
                *hz_lbl_ip;
static lv_obj_t *es_lbl[6], *es_when_lbl;
/* hubs (PG_HUB) */
static lv_obj_t *hb_st, *hb_fx, *hb_rgb, *hb_br, *hb_swatch, *hb_dot,
                *hb_state_lbl, *hb_sl, *hb_sl_lbl, *hb_case_tg, *hb_case_lbl,
                *hb_node_lbl[3];
/* overlays */
static lv_obj_t *ov_np, *np_title, *np_val, *np_max_lbl, *np_unit_lbl,
                *np_cur_lbl, *np_pre_lbl[4], *np_del_lbl,
                *np_off_btn, *np_cancel_btn;
static lv_obj_t *ov_speed, *ov_confirm, *cf_msg, *toast_lbl;
static lv_obj_t *ov_alert, *al_msg, *al_title, *al_sub;
/* PI NETWORK modali (Health sayfasindaki QR kutusuna dokununca acilir) */
static lv_obj_t *ov_pinet, *pn_st, *pn_ssid, *pn_ip, *pn_sig, *pn_dot,
                *pn_hint;
/* Lock screen, layout "D" (dashboard): clock + progress on top, three heater
 * cards, four fan tiles, slide-to-unlock. sv_fname sits under the clock,
 * sv_prog/sv_sub are the right-hand pair (hidden when idle). */
static lv_obj_t *ov_saver, *sv_clock, *sv_fname, *sv_prog, *sv_sub, *sv_state,
                *sv_bar, *sv_slide, *sv_slide_lbl, *sv_hint;
#define SV_HEAT_N 3
#define SV_FAN_N  4
static lv_obj_t *sv_hc_cur[SV_HEAT_N], *sv_hc_tgt[SV_HEAT_N];  /* heater cards */
static lv_obj_t *sv_fc_val[SV_FAN_N];                          /* fan tiles   */
static lv_obj_t *tb_logo_lbl;
static lv_obj_t *mac_prog, *fil_prog;   /* yukleme ilerleme etiketleri */
static lv_timer_t *toast_tm, *saver_tm;
/* home hero thumbnail */
static lv_obj_t *h_thumb, *h_thumb_ph;

/* ---- thumbnail buffer (96x96 RGB565) ---- */
#define TH_W 96
#define TH_H 96
#define TH_CHUNK 135
static uint8_t thumb_px[TH_W * TH_H * 2];
static lv_image_dsc_t thumb_dsc;
static int th_total = 0, th_got = 0;
static bool thumb_valid = false;

/* numpad durumu */
enum { NP_NOZZLE, NP_BED, NP_CHAMBER, NP_EXTSPD,
       NP_SPEED, NP_FLOW, NP_PART, NP_AUX, NP_IP, NP_PORT, NP_N };
static int  np_ctx = NP_NOZZLE;
static char np_buf[20] = "";
static bool np_fresh = true;

/* demo: her baglam icin baslik / birim / tavan / 4 hazir deger */
typedef struct {
    const char *t;
    const char *u;
    int         max;
    const char *pre[4];
    uint8_t     dot;      /* 1 = IP/hostname (nokta tusu, uzun buffer) */
    uint8_t     off;      /* 1 = alt sirada OFF butonu gosterilir */
} np_spec_t;
static const np_spec_t NPS[NP_N] = {
    { "Nozzle target",   "C",    300, { "210", "240", "255", "OFF" }, 0, 1 },
    { "Bed target",      "C",    120, { "60",  "80",  "100", "OFF" }, 0, 1 },
    { "Chamber target",  "C",     60, { "40",  "50",  "55",  "OFF" }, 0, 1 },
    { "Extrusion speed", "mm/s",  60, { "3",   "5",   "10",  "25"  }, 0, 0 },
    { "Speed factor",    "%",    300, { "50",  "100", "150", "200" }, 0, 0 },
    { "Flow factor",     "%",    200, { "90",  "95",  "100", "105" }, 0, 0 },
    { "Part fan",        "%",    100, { "0",   "50",  "80",  "100" }, 0, 1 },
    { "Aux fan",         "%",    100, { "0",   "30",  "60",  "100" }, 0, 1 },
    { "Moonraker IP",    "",       0, { "192.168.1.42", "10.0.0.20",
                                        "mainsail.local", "127.0.0.1" }, 1, 0 },
    { "Moonraker port",  "",   65535, { "7125", "7126", "80", "443" }, 0, 0 },
};

/* confirm durumu */
static void (*cf_action)(void);

/* ---- lazy sayfa kurulumu: SADECE aktif sayfa bellekte tutulur ----
 * (LVGL havuzu sinirli; tum sayfalari ayni anda kurmak havuzu tuketiyor) */
static void build_home(void);
static void build_move(void);
static void build_temp(void);
static void build_macros(void);
static void build_files(void);
static void build_console(void);
static void build_settings(void);
static void build_exclude(void);
static void build_wifi(void);
static void build_diag(void);
static void build_preprint(void);
static void build_queue(void);
static void build_health(void);
static void build_spool(void);
static void build_hub(void);
static void hub_render(void);
static void spool_refresh(void);
static void spm_render(void);
static void temp_rest_refresh(void);
static void legend_sync(void);
static void home_extra_refresh(void);
static void wifi_nets_render(void);
static void wifi_test_render(void);
static int mac_window_row = -1, fil_window_row = -1;
typedef struct { lv_obj_t *row, *name, *hint, *star, *fav, *hide; int index, slot; } list_cell_t;
static list_cell_t file_cells[5], macro_cells[24];
static int fil_page=0, fil_pages=1;
static int mac_page=0, mac_pages=1;
static lv_obj_t *mac_page_label,*mac_prev,*mac_next;
static lv_obj_t *fil_page_label, *fil_prev, *fil_next;
static void files_window_update(void);
static void macros_window_update(void);

static void macros_render(void);
static void files_render(void);
static void objs_render(void);
static void queue_render(void);
static void health_render(void);
static void diag_render(void);
static void chart_reload(void);
static void macflags_apply(void);
static void heat_txt(char *b, size_t n, int idx);
static void show_page(int idx);
static void bs_open_cb(lv_event_t *e);     /* Z babystep modal (Move section) */
static void build_babystep(void);
static void bs_render(void);
static uint16_t dd_get_selected(lv_obj_t *f);
static void dd_modal_close(void);
static uint8_t mac_retry = 0, fil_retry = 0;
static char (*macro_rx_names)[128];
static int macro_rx_count;
static char (*file_rx_names)[512];
static int mac_expect = 0, mac_rx = 0;   /* kayip paket tespiti icin */
static int fil_expect = 0, fil_rx = 0;
/* liste bekcisi: son istekten beri gecen sure (end kaybolursa kurtarir) */
static uint32_t mac_req_tick = 0, fil_req_tick = 0, obj_req_tick = 0;
static void req_macros(void) {
    M.mac_loading = true;
    mac_req_tick = lv_tick_get();
    deck_request("macros");
}
static void req_files(void) {
    M.fil_loading = true;
    fil_req_tick = lv_tick_get();
    deck_request("files");
}
static void req_objs(void) {
    M.obj_loading = true;
    obj_req_tick = lv_tick_get();
    deck_request("objs");
}
static lv_obj_t *con_send_b;

/* console gecmisi RAM'de tutulur; sayfa yikilip kurulunca geri basilir */
#define CON_KEEP 24
static char    con_hist[CON_KEEP][96];
static uint8_t con_hkind[CON_KEEP];
static int     con_hn = 0, con_hhead = 0;

static const float STEPS[5]  = { 0.1f, 1, 10, 50, 100 };
static const int   AMOUNTS[6] = { 1, 5, 10, 25, 50, 100 };

/* Sicaklik alarmi esikleri (0 = alarm yok). Histerezis: esik-5'te kurulur. */
static const int HEAT_ALARM[UI_HEAT_N] = { 0, 0, 0, 0, 60, 80 };
static bool heat_alarm_fired[UI_HEAT_N];

/* isitici/sensor slot isimleri — home ekstra satirlari, temp kartlari,
 * grafik legend'i ve alarm mesaji ayni tabloyu kullanir */
static const char *HEAT_NAME[UI_HEAT_N] = {
    "Nozzle", "Bed", "Chamber", "Chamber 2", "Power Bay", "XY Drivers"
};
static const char *HEAT_CAPS[UI_HEAT_N] = {
    "NOZZLE", "BED", "CHAMBER", "CHAMBER 2", "POWER BAY", "XY DRIVERS"
};
static const char *HEAT_SHORT[UI_HEAT_N] = {
    "Noz", "Bed", "Cha", "Ch2", "PB", "XY"
};
static void heat_txt(char *b, size_t n, int idx);   /* asagida tanimli */
/* grafikte her sensor ayri renk (son ikisi temadan bagimsiz sabit) */
static lv_color_t heat_col(int i) {
    switch (i) {
    case UI_HEAT_NOZZLE:   return C(noz);
    case UI_HEAT_BED:      return C(bed);
    case UI_HEAT_CHAMBER:  return C(cha);
    case UI_HEAT_CHAMBER2: return C(fan);
    case UI_HEAT_POWERBAY: return C(good);
    default:               return lv_color_hex(0xc77dff);
    }
}

/* ==================== SENSOR KAYIT DEFTERI (temp kartlari) ====================
 * Kart sirasi: NOZZLE, BED, CHAMBER, XY DRIVERS, POWER BAY, CHAMBER 2.
 * Ilk 5 giris ayri kart alir; kalan her sey 6. kartta metin olarak listelenir.
 * Sirayi degistirmek icin YALNIZCA bu tabloyu duzenle.                      */
static const int SENS_ORDER[UI_HEAT_N] = {
    UI_HEAT_NOZZLE, UI_HEAT_BED, UI_HEAT_CHAMBER,
    UI_HEAT_XYDRV, UI_HEAT_POWERBAY, UI_HEAT_CHAMBER2
};

typedef struct {
    int  k;                /* 0..SENS_N-1 kanal indeksi */
    const char *cap;       /* kart basligi  */
    const char *sh;        /* legend kisaltmasi */
    lv_color_t  col;
    bool set;              /* hedefi ayarlanabilir mi (SET butonu) */
} sens_t;

/* ek sensor renkleri (temadan bagimsiz dongu) */
static lv_color_t xtra_col(int j) {
    switch (j % 3) {
    case 0:  return C(muted);
    case 1:  return C(good);
    default: return C(dim);
    }
}

/* gorunen sensorleri kart sirasina gore doldurur, adet dondurur */
static int sens_list(sens_t *out, int max) {
    int n = 0;
    for (int q = 0; q < UI_HEAT_N && n < max; q++) {
        int i = SENS_ORDER[q];
        if (!M.heat_seen[i]) continue;
        out[n].k   = i;
        out[n].cap = HEAT_CAPS[i];
        out[n].sh  = HEAT_SHORT[i];
        out[n].col = heat_col(i);
        out[n].set = (i < 3);          /* nozzle / bed / chamber */
        n++;
    }
    for (int j = 0; j < M.nxtra && n < max; j++) {
        out[n].k   = UI_HEAT_N + j;
        out[n].cap = M.xtra_nm[j];
        out[n].sh  = M.xtra_sh[j];
        out[n].col = xtra_col(j);
        out[n].set = false;
        n++;
    }
    return n;
}
static int sens_val(int k) {
    if (k < 0 || k >= SENS_N) return -1;
    if (k < UI_HEAT_N) return M.heat_seen[k] ? M.heat_cur[k] : -1;
    return (k - UI_HEAT_N < M.nxtra) ? M.xtra_v[k - UI_HEAT_N] : -1;
}
static bool sens_seen(int k) {
    if (k < 0 || k >= SENS_N) return false;
    if (k < UI_HEAT_N) return M.heat_seen[k];
    return (k - UI_HEAT_N) < M.nxtra;
}
static lv_color_t sens_col(int k) {
    if (k < UI_HEAT_N) return heat_col(k);
    return xtra_col(k - UI_HEAT_N);
}
static const char *sens_short(int k) {
    if (k < 0 || k >= SENS_N) return "?";
    if (k < UI_HEAT_N) return HEAT_SHORT[k];
    return (k - UI_HEAT_N < M.nxtra) ? M.xtra_sh[k - UI_HEAT_N] : "?";
}
static void sens_str(char *b, size_t n, int k) {
    if (!sens_seen(k)) { snprintf(b, n, "--"); return; }
    snprintf(b, n, "%d\xC2\xB0", sens_val(k));
}
static void sens_sub(char *b, size_t n, int k) {
    if (k < 3) {
        if (M.heat_has[k] && M.heat_tgt[k] > 0)
            snprintf(b, n, "/ %d target", M.heat_tgt[k]);
        else
            snprintf(b, n, "no target");
        return;
    }
    snprintf(b, n, "read only");
}

/* -------- grafik seri gorunurlugu (NVS'te kalici bit maskesi) -------- */
static bool chart_hid(int k) { return (M.chart_off >> k) & 1u; }
static void chart_mask_toggle(int k) {
    M.chart_off ^= (1u << k);
    deck_chartmask_save(M.chart_off);
}

/* ============================ PAYLASIMLI STILLER ============================
 * Her objeye tek tek lokal stil basmak LVGL havuzunu tuketiyor (OOM =
 * lv_conf'un assert handler'i while(1) = donma!). Cok kullanilan kaliplar
 * paylasilan lv_style_t'lerde tutulur; obje basina maliyet ~sifir. */
static lv_style_t ST_CARD, ST_SQ, ST_SQ_PR, ST_ROW, ST_FIELD, ST_NAVB, ST_BADGE;
static lv_style_t ST_SL_MAIN, ST_SL_IND, ST_SL_KNOB;
static lv_style_t ST_F12, ST_F14, ST_F16, ST_F18, ST_F20, ST_F22, ST_F28, ST_F48;
/* demo primitifleri */
static lv_style_t ST_TAP;   /* tappable boxes: carries the release fade */
static lv_style_t ST_BOX, ST_BOX2, ST_BTN, ST_BTN_PR, ST_SLIM, ST_SLIM_IND,
                  ST_SLIM_KNOB;
static void styles_init(void) {
    static bool inited = false;
    lv_style_t *all[] = { &ST_CARD, &ST_SQ, &ST_SQ_PR, &ST_ROW, &ST_FIELD,
                          &ST_NAVB, &ST_BADGE, &ST_SL_MAIN, &ST_SL_IND,
                          &ST_SL_KNOB, &ST_F12, &ST_F14, &ST_F16, &ST_F18,
                          &ST_F20, &ST_F22, &ST_F28, &ST_F48, &ST_BOX, &ST_BOX2, &ST_BTN,
                          &ST_BTN_PR, &ST_SLIM, &ST_SLIM_IND, &ST_SLIM_KNOB,
                          &ST_TAP };
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); i++) {
        if (inited) lv_style_reset(all[i]);
        else        lv_style_init(all[i]);
    }
    inited = true;

    lv_style_set_bg_color(&ST_CARD, C(card));
    lv_style_set_bg_opa(&ST_CARD, LV_OPA_COVER);
    lv_style_set_border_color(&ST_CARD, C(line));
    lv_style_set_border_width(&ST_CARD, 1);
    lv_style_set_radius(&ST_CARD, 12);
    lv_style_set_pad_all(&ST_CARD, 10);
    lv_style_set_shadow_width(&ST_CARD, 0);

    /* demo ".c" — mutlak konumlu kart: radius 10, border 1, pad 0 */
    lv_style_set_bg_color(&ST_BOX, C(card));
    lv_style_set_bg_opa(&ST_BOX, LV_OPA_COVER);
    lv_style_set_border_color(&ST_BOX, C(line));
    lv_style_set_border_width(&ST_BOX, 1);
    lv_style_set_radius(&ST_BOX, 10);
    lv_style_set_pad_all(&ST_BOX, 0);
    lv_style_set_shadow_width(&ST_BOX, 0);
    lv_style_set_text_font(&ST_BOX, &lv_font_montserrat_14);
    /* demo ".c2" */
    lv_style_set_bg_color(&ST_BOX2, C(card2));

    /* demo ".b" — buton */
    lv_style_set_bg_color(&ST_BTN, C(card2));
    lv_style_set_bg_opa(&ST_BTN, LV_OPA_COVER);
    lv_style_set_border_color(&ST_BTN, C(line));
    lv_style_set_border_width(&ST_BTN, 1);
    lv_style_set_radius(&ST_BTN, 9);
    lv_style_set_pad_all(&ST_BTN, 0);
    lv_style_set_shadow_width(&ST_BTN, 0);
    lv_style_set_text_color(&ST_BTN, C(ink));
    lv_style_set_text_font(&ST_BTN, &lv_font_montserrat_14);
    /* Press feedback. The old pressed colour was chip vs card2 -- a few
     * levels of grey, gone the instant the finger lifts -- so a tap looked
     * like nothing happened. Now: accent-tinted fill + accent border + a
     * 2 px dip while held, and on release it FADES back over 220 ms, so even
     * a quick tap that only lives for one input read is visible. Voyager's
     * .btn:active does the same with scale; scale is off limits here
     * (transform_scale needs a layer buffer, see build_saver), translate is
     * not. The release fade lives on the DEFAULT-state style because LVGL
     * takes the transition from the state being entered. */
    static const lv_style_prop_t TR_PROPS[] = {
        LV_STYLE_BG_COLOR, LV_STYLE_BORDER_COLOR, LV_STYLE_TRANSLATE_Y, 0 };
    static lv_style_transition_dsc_t TR_RELEASE;
    lv_style_transition_dsc_init(&TR_RELEASE, TR_PROPS, lv_anim_path_ease_out,
                                 220, 0, NULL);
    /* ...and the pressed style carries a 0 ms one, otherwise the release
     * fade (still active underneath) would also slow down the press. */
    static lv_style_transition_dsc_t TR_PRESS;
    lv_style_transition_dsc_init(&TR_PRESS, TR_PROPS, lv_anim_path_linear,
                                 0, 0, NULL);
    lv_style_set_transition(&ST_BTN, &TR_RELEASE);
    lv_style_set_transition(&ST_TAP, &TR_RELEASE);
    lv_style_set_transition(&ST_BTN_PR, &TR_PRESS);
    lv_style_set_bg_color(&ST_BTN_PR, C(sel));
    lv_style_set_border_color(&ST_BTN_PR, C(accent));
    lv_style_set_translate_y(&ST_BTN_PR, 2);

    lv_style_set_bg_color(&ST_SQ, C(card2));
    lv_style_set_bg_opa(&ST_SQ, LV_OPA_COVER);
    lv_style_set_border_color(&ST_SQ, C(line));
    lv_style_set_border_width(&ST_SQ, 1);
    lv_style_set_radius(&ST_SQ, 9);
    lv_style_set_pad_all(&ST_SQ, 4);
    lv_style_set_pad_row(&ST_SQ, 5);
    lv_style_set_shadow_width(&ST_SQ, 0);
    lv_style_set_layout(&ST_SQ, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(&ST_SQ, LV_FLEX_FLOW_COLUMN);
    lv_style_set_flex_main_place(&ST_SQ, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_cross_place(&ST_SQ, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&ST_SQ, LV_FLEX_ALIGN_CENTER);

    lv_style_set_bg_color(&ST_SQ_PR, C(sel));
    lv_style_set_border_color(&ST_SQ_PR, C(accent));
    lv_style_set_translate_y(&ST_SQ_PR, 2);
    lv_style_set_transition(&ST_SQ_PR, &TR_PRESS);
    lv_style_set_transition(&ST_SQ, &TR_RELEASE);

    lv_style_set_bg_color(&ST_ROW, C(card));
    lv_style_set_bg_opa(&ST_ROW, LV_OPA_COVER);
    lv_style_set_border_color(&ST_ROW, C(line));
    lv_style_set_border_width(&ST_ROW, 1);
    lv_style_set_radius(&ST_ROW, 10);
    lv_style_set_pad_all(&ST_ROW, 8);
    lv_style_set_shadow_width(&ST_ROW, 0);

    lv_style_set_bg_color(&ST_FIELD, C(field));
    lv_style_set_bg_opa(&ST_FIELD, LV_OPA_COVER);
    lv_style_set_border_color(&ST_FIELD, C(line));
    lv_style_set_border_width(&ST_FIELD, 1);
    lv_style_set_radius(&ST_FIELD, 8);
    lv_style_set_shadow_width(&ST_FIELD, 0);
    lv_style_set_text_color(&ST_FIELD, C(ink));
    lv_style_set_text_font(&ST_FIELD, &lv_font_montserrat_14);

    lv_style_set_radius(&ST_NAVB, 9);
    lv_style_set_pad_all(&ST_NAVB, 2);
    lv_style_set_pad_row(&ST_NAVB, 1);
    lv_style_set_border_width(&ST_NAVB, 0);
    lv_style_set_shadow_width(&ST_NAVB, 0);
    lv_style_set_layout(&ST_NAVB, LV_LAYOUT_FLEX);
    lv_style_set_flex_flow(&ST_NAVB, LV_FLEX_FLOW_COLUMN);
    lv_style_set_flex_main_place(&ST_NAVB, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_cross_place(&ST_NAVB, LV_FLEX_ALIGN_CENTER);
    lv_style_set_flex_track_place(&ST_NAVB, LV_FLEX_ALIGN_CENTER);

    lv_style_set_radius(&ST_BADGE, 8);
    lv_style_set_pad_hor(&ST_BADGE, 6);
    lv_style_set_pad_ver(&ST_BADGE, 1);
    lv_style_set_bg_opa(&ST_BADGE, LV_OPA_COVER);
    lv_style_set_text_font(&ST_BADGE, &lv_font_montserrat_12);

    lv_style_set_bg_color(&ST_SL_MAIN, C(track));
    lv_style_set_bg_opa(&ST_SL_MAIN, LV_OPA_COVER);
    lv_style_set_radius(&ST_SL_MAIN, LV_RADIUS_CIRCLE);

    lv_style_set_bg_color(&ST_SL_IND, C(accent2));
    lv_style_set_bg_grad_color(&ST_SL_IND, lv_color_hex(0x7ec5ff));
    lv_style_set_bg_grad_dir(&ST_SL_IND, LV_GRAD_DIR_HOR);
    lv_style_set_radius(&ST_SL_IND, LV_RADIUS_CIRCLE);

    lv_style_set_bg_color(&ST_SL_KNOB, lv_color_hex(0xffffff));
    lv_style_set_border_color(&ST_SL_KNOB, C(accent2));
    lv_style_set_border_width(&ST_SL_KNOB, 3);
    lv_style_set_pad_all(&ST_SL_KNOB, 5);
    lv_style_set_shadow_width(&ST_SL_KNOB, 0);
    /* topuz cap = ray yuksekligi(10) + 2*5 = 20 -> yaricap 10; MAIN'e ayni
     * kadar yatay pad verilirse topuz iki uctan da disari tasmaz */
    lv_style_set_pad_hor(&ST_SL_MAIN, 10);

    /* demo ".sl" — ince fan slideri (14 px, topuzsuz) */
    lv_style_set_bg_color(&ST_SLIM, C(field));
    lv_style_set_bg_opa(&ST_SLIM, LV_OPA_COVER);
    lv_style_set_border_color(&ST_SLIM, C(line));
    lv_style_set_border_width(&ST_SLIM, 1);
    lv_style_set_radius(&ST_SLIM, 7);
    /* topuz cap = ray(14) + 2*3 = 20 -> yaricap 10 kadar yatay pad:
     * topuz %0'da soldan, %100'de sagdan disari tasmaz */
    lv_style_set_pad_hor(&ST_SLIM, 10);
    lv_style_set_bg_color(&ST_SLIM_IND, C(fan));
    lv_style_set_bg_opa(&ST_SLIM_IND, LV_OPA_COVER);
    lv_style_set_radius(&ST_SLIM_IND, 7);
    /* topuz: 14 px rayin uzerinde 20 px beyaz daire — surukleyebilecegi belli olsun */
    lv_style_set_bg_color(&ST_SLIM_KNOB, lv_color_hex(0xffffff));
    lv_style_set_bg_opa(&ST_SLIM_KNOB, LV_OPA_COVER);
    lv_style_set_pad_all(&ST_SLIM_KNOB, 3);
    lv_style_set_radius(&ST_SLIM_KNOB, LV_RADIUS_CIRCLE);
    lv_style_set_border_color(&ST_SLIM_KNOB, C(fan));
    lv_style_set_border_width(&ST_SLIM_KNOB, 2);
    lv_style_set_shadow_width(&ST_SLIM_KNOB, 0);

    lv_style_set_text_font(&ST_F12, &lv_font_montserrat_12);
    lv_style_set_text_font(&ST_F14, &lv_font_montserrat_14);
    lv_style_set_text_font(&ST_F16, &lv_font_montserrat_16);
    lv_style_set_text_font(&ST_F18, &lv_font_montserrat_18);
    lv_style_set_text_font(&ST_F20, &lv_font_montserrat_20);
    lv_style_set_text_font(&ST_F22, &lv_font_montserrat_22);
    lv_style_set_text_font(&ST_F28, &lv_font_montserrat_28);
    lv_style_set_text_font(&ST_F48, &lv_font_montserrat_48);
}
static lv_style_t *font_style(const lv_font_t *f) {
    if (f == &lv_font_montserrat_12) return &ST_F12;
    if (f == &lv_font_montserrat_16) return &ST_F16;
    /* 18 and 22 used to be missing here and silently fell through to 14:
     * the Temp page values and the lock screen cards asked for 22 and got
     * 14. Both fonts are enabled in lv_conf.h. */
    if (f == &lv_font_montserrat_18) return &ST_F18;
    if (f == &lv_font_montserrat_20) return &ST_F20;
    if (f == &lv_font_montserrat_22) return &ST_F22;
    if (f == &lv_font_montserrat_28) return &ST_F28;
    if (f == &lv_font_montserrat_48) return &ST_F48;
    return &ST_F14;
}

/* ============================ KUCUK YARDIMCILAR ============================ */
static void lbl_set(lv_obj_t *l, const char *txt) {
    if (!l) return;
    const char *cur = lv_label_get_text(l);
    if (!cur || strcmp(cur, txt) != 0) lv_label_set_text(l, txt);
}
static void lbl_fmt(lv_obj_t *l, const char *fmt, ...) {
    if (!l) return;
    char b[80]; va_list ap; va_start(ap, fmt);
    vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
    lbl_set(l, b);
}

/* duz panel/kart */
static lv_obj_t *mk_card(lv_obj_t *par) {
    lv_obj_t *o = lv_obj_create(par);
    lv_obj_add_style(o, &ST_CARD, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
static lv_obj_t *mk_label(lv_obj_t *par, const lv_font_t *f, lv_color_t col,
                          const char *txt) {
    lv_obj_t *l = lv_label_create(par);
    lv_obj_remove_flag(l, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_style(l, font_style(f), 0);
    deck_style_text_color(l, col, 0);
    lv_label_set_text(l, txt);
    return l;
}

/* ---------- demo primitifleri: mutlak konumlu kutu / buton / yazi ---------- */
/* demo ".c" / ".c c2" */
static lv_obj_t *mk_box(lv_obj_t *par, int x, int y, int w, int h, bool c2) {
    lv_obj_t *o = lv_obj_create(par);
    lv_obj_add_style(o, &ST_BOX, 0);
    if (c2) lv_obj_add_style(o, &ST_BOX2, 0);
    lv_obj_set_size(o, w, h);
    lv_obj_set_pos(o, x, y);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}
/* a box that acts as a button gets the same press feedback */
static void tap_fx(lv_obj_t *o) {
    lv_obj_add_style(o, &ST_TAP, 0);
    lv_obj_add_style(o, &ST_BTN_PR, LV_STATE_PRESSED);
}
/* demo yazi siniflari: konumlu etiket kisayollari */
static lv_obj_t *T(lv_obj_t *par, int x, int y, const lv_font_t *f,
                   lv_color_t col, const char *txt) {
    lv_obj_t *l = mk_label(par, f, col, txt);
    lv_obj_set_pos(l, x, y);
    return l;
}
/* sagdan hizali etiket (demo'da text-align:right olan degerler) */
static lv_obj_t *TR(lv_obj_t *par, int x, int y, int w, const lv_font_t *f,
                    lv_color_t col, const char *txt) {
    lv_obj_t *l = mk_label(par, f, col, txt);
    lv_obj_set_width(l, w);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(l, x, y);
    return l;
}
#define Tk(p,x,y,s)    T(p,x,y,&lv_font_montserrat_12,C(muted),s)
#define Tdim(p,x,y,s)  T(p,x,y,&lv_font_montserrat_12,C(dim),s)
#define Tv(p,x,y,s)    T(p,x,y,&lv_font_montserrat_14,C(ink),s)

/* demo ".b" buton turleri */
enum { BK_DEF = 0, BK_PRI, BK_DAN, BK_ON, BK_GHOST };
static lv_obj_t *mk_btn(lv_obj_t *par, int x, int y, int w, int h,
                        const char *txt, int kind, const lv_font_t *f,
                        lv_event_cb_t cb, void *ud) {
    lv_obj_t *b = lv_button_create(par);
    lv_obj_add_style(b, &ST_BTN, 0);
    lv_obj_add_style(b, &ST_BTN_PR, LV_STATE_PRESSED);
    lv_obj_set_size(b, w, h);
    lv_obj_set_pos(b, x, y);
    /* Touch tolerance: a tap up to 4 px outside the drawn edge still counts.
     * Buttons in a row sit >= 8 px apart, so neighbours never overlap; where
     * they would, the later (topmost) sibling wins, which is harmless. */
    lv_obj_set_ext_click_area(b, 4);
    lv_color_t tx = C(ink);
    switch (kind) {
    case BK_PRI:
        deck_style_bg_color(b, C(accent), 0);
        deck_style_border_color(b, C(accent), 0);
        tx = lv_color_hex(0xffffff);
        break;
    case BK_DAN:
        deck_style_border_color(b, C(dang_bd), 0);
        tx = C(accent);
        break;
    case BK_ON:
        deck_style_bg_color(b, C(sel), 0);
        deck_style_border_color(b, C(accent), 0);
        tx = C(accent);
        break;
    case BK_GHOST:
        /* obje opakligi (style_opa) LVGL'de layer tamponu ayirir; 64 KB'lik
         * havuzda bu tahsis patlarsa donma olur. Parca opakligi kullan. */
        lv_obj_set_style_bg_opa(b, LV_OPA_30, 0);
        lv_obj_set_style_border_opa(b, LV_OPA_30, 0);
        /* BUGFIX: geri cagirimi olan ghost buton (modal kapatma X'i) gercek
         * bir butondur; CLICKABLE bayragini silmek onu olu hale getiriyordu.
         * Sadece dekoratif (cb == NULL) olanlar tiklanamaz kalir. */
        lv_obj_set_style_text_opa(b, cb ? LV_OPA_COVER : LV_OPA_40, 0);
        if (!cb) lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE);
        tx = C(muted);
        break;
    default: break;
    }
    /* BUGFIX: txt == NULL -> etiket yok (cagiran kendi etiketini koyar),
     * txt == ""  -> BOS etiket olustur. Eskiden bos metinde hic etiket
     * yaratilmadigi icin lv_obj_get_child(b,0) NULL donuyor ve numpad
     * hazir deger butonlari sonsuza kadar bos kaliyordu. */
    if (txt) {
        lv_obj_t *l = mk_label(b, f ? f : &lv_font_montserrat_14, tx, txt);
        lv_obj_center(l);
    }
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, ud);
    return b;
}

/* demo ".bar" — ilerleme cizgisi (h 8, r 5) */
static lv_obj_t *mk_pbar(lv_obj_t *par, int x, int y, int w, int h,
                         lv_color_t fill) {
    lv_obj_t *b = lv_bar_create(par);
    lv_obj_set_size(b, w, h);
    lv_obj_set_pos(b, x, y);
    lv_bar_set_range(b, 0, 100);
    deck_style_bg_color(b, C(chip), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(b, h / 2 + 1, LV_PART_MAIN);
    deck_style_bg_color(b, fill, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(b, h / 2 + 1, LV_PART_INDICATOR);
    return b;
}

/* demo ".sl" — ince slider (fan/parlaklik) */
static lv_obj_t *mk_slim(lv_obj_t *par, int x, int y, int w, bool accent,
                         lv_event_cb_t cb, void *ud) {
    lv_obj_t *s = lv_slider_create(par);
    lv_slider_set_range(s, 0, 100);
    lv_obj_set_size(s, w, 14);
    lv_obj_set_pos(s, x, y);
    /* 14 px is ~2 mm on the 5" panel: grabbing it needed a precise tap.
     * Accept touches 12 px above/below the track as well. */
    lv_obj_set_ext_click_area(s, 12);
    lv_obj_add_style(s, &ST_SLIM, LV_PART_MAIN);
    lv_obj_add_style(s, &ST_SLIM_IND, LV_PART_INDICATOR);
    lv_obj_add_style(s, &ST_SLIM_KNOB, LV_PART_KNOB);
    if (accent) deck_style_bg_color(s, C(accent), LV_PART_INDICATOR);
    if (cb) lv_obj_add_event_cb(s, cb, LV_EVENT_RELEASED, ud);
    return s;
}

/* demo ".tg" — 44x24 anahtar */
static lv_obj_t *mk_toggle(lv_obj_t *par, int x, int y, bool on,
                           lv_event_cb_t cb, void *ud) {
    lv_obj_t *sw = lv_switch_create(par);
    lv_obj_set_size(sw, 44, 24);
    lv_obj_set_pos(sw, x, y);
    lv_obj_set_ext_click_area(sw, 10);
    deck_style_bg_color(sw, C(chip), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(sw, 0, LV_PART_MAIN);
    lv_obj_set_style_radius(sw, 13, LV_PART_MAIN);
    deck_style_bg_color(sw, C(accent), LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_set_style_radius(sw, 13, LV_PART_INDICATOR);
    deck_style_bg_color(sw, lv_color_hex(0xd8d8de), LV_PART_KNOB);
    lv_obj_set_style_radius(sw, 10, LV_PART_KNOB);
    lv_obj_set_style_shadow_width(sw, 0, LV_PART_KNOB);
    if (on) lv_obj_add_state(sw, LV_STATE_CHECKED);
    if (cb) lv_obj_add_event_cb(sw, cb, LV_EVENT_VALUE_CHANGED, ud);
    return sw;
}

/* LV_SYMBOL'de kar tanesi yok — 3 kesisen cizgiyle ciziyoruz (Cooldown) */
static lv_point_precise_t SNOW_A[2] = { {9, 0}, {9, 18} };
static lv_point_precise_t SNOW_B[2] = { {1, 4}, {17, 14} };
static lv_point_precise_t SNOW_C[2] = { {1, 14}, {17, 4} };
static lv_obj_t *mk_snowflake(lv_obj_t *par, int x, int y, lv_color_t col) {
    lv_obj_t *w = lv_obj_create(par);
    lv_obj_set_size(w, 18, 18);
    lv_obj_set_pos(w, x, y);
    lv_obj_set_style_bg_opa(w, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(w, 0, 0);
    lv_obj_set_style_pad_all(w, 0, 0);
    lv_obj_clear_flag(w, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(w, LV_OBJ_FLAG_CLICKABLE);
    lv_point_precise_t *pp[3] = { SNOW_A, SNOW_B, SNOW_C };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *ln = lv_line_create(w);
        lv_line_set_points(ln, pp[i], 2);
        lv_obj_set_style_line_color(ln, col, 0);
        lv_obj_set_style_line_width(ln, 2, 0);
        lv_obj_set_style_line_rounded(ln, true, 0);
    }
    return w;
}

/* dikey ikon+yazi butonu (mockup ".sq") */
typedef enum { SQ_PLAIN, SQ_WARN, SQ_DANG } sq_kind_t;
static lv_obj_t *mk_sq(lv_obj_t *par, const char *icon, const char *txt,
                       sq_kind_t kind, lv_event_cb_t cb, void *ud) {
    lv_obj_t *b = lv_button_create(par);
    lv_obj_add_style(b, &ST_SQ, 0);
    lv_obj_add_style(b, &ST_SQ_PR, LV_STATE_PRESSED);
    lv_obj_set_ext_click_area(b, 4);
    lv_color_t tx = C(ink);
    if (kind == SQ_WARN) {
        deck_style_border_color(b, C(warn_bd), 0);
        tx = C(warn_tx);
    } else if (kind == SQ_DANG) {
        deck_style_border_color(b, C(dang_bd), 0);
        tx = C(dang_tx);
    }
    if (icon && icon[0]) mk_label(b, &lv_font_montserrat_16, tx, icon);
    if (txt && txt[0])   mk_label(b, &lv_font_montserrat_12, tx, txt);
    if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, ud);
    return b;
}

/* slider (mavi dolgu + beyaz topuz) */
static lv_obj_t *mk_slider(lv_obj_t *par, lv_event_cb_t cb, void *ud) {
    lv_obj_t *s = lv_slider_create(par);
    lv_slider_set_range(s, 0, 100);
    lv_obj_set_height(s, 10);
    lv_obj_set_ext_click_area(s, 12);
    lv_obj_add_style(s, &ST_SL_MAIN, LV_PART_MAIN);
    lv_obj_add_style(s, &ST_SL_IND, LV_PART_INDICATOR);
    lv_obj_add_style(s, &ST_SL_KNOB, LV_PART_KNOB);
    if (cb) lv_obj_add_event_cb(s, cb, LV_EVENT_RELEASED, ud);
    return s;
}

/* kucuk rozet (ON/OFF) */
static lv_obj_t *mk_badge(lv_obj_t *par) {
    lv_obj_t *l = lv_label_create(par);
    lv_obj_add_style(l, &ST_BADGE, 0);
    lv_obj_add_flag(l, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(l, LV_ALIGN_TOP_RIGHT, -4, 4);
    return l;
}
static void badge_apply(lv_obj_t *b, bool on) {
    if (!b) return;
    lbl_set(b, on ? "ON" : "OFF");
    deck_style_bg_color(b, on ? C(on_bg) : C(chip), 0);
    deck_style_text_color(b, on ? C(on_tx) : C(muted), 0);
}
/* ============================ TOAST ============================ */
static void toast_hide_cb(lv_timer_t *t) {
    (void)t;
    if (toast_lbl) lv_obj_add_flag(toast_lbl, LV_OBJ_FLAG_HIDDEN);
    toast_tm = NULL;
}
void ui_toast(const char *msg) {
    if (!toast_lbl) return;
    lbl_set(toast_lbl, msg);
    lv_obj_clear_flag(toast_lbl, LV_OBJ_FLAG_HIDDEN);
    /* BUGFIX: every overlay that opens with move_foreground (confirm, speed,
     * Z offset, lock screen) ended up ABOVE the toast, so "no ack", "Not
     * during a print" etc. were drawn underneath it and never seen. */
    lv_obj_move_foreground(toast_lbl);
    if (toast_tm) lv_timer_del(toast_tm);
    /* uzun mesajlar (Klipper hatalari) 2 satira sarilir; okumaya vakit ver */
    toast_tm = lv_timer_create(toast_hide_cb,
                               strlen(msg) > 40 ? 3500 : 1800, NULL);
    lv_timer_set_repeat_count(toast_tm, 1);
}

/* ============================ ALERT POPUP (tek OK) ============================ */
static void al_ok(lv_event_t *e) {
    (void)e;
    lv_obj_add_flag(ov_alert, LV_OBJ_FLAG_HIDDEN);
}
static void al_fwre(lv_event_t *e) {
    (void)e;
    deck_gcode("FIRMWARE_RESTART");
    lv_obj_add_flag(ov_alert, LV_OBJ_FLAG_HIDDEN);
    ui_toast("Firmware restart");
}
static void show_alert(const char *msg) {
    if (!ov_alert) return;
    lbl_set(al_msg, msg ? msg : "");
    lv_obj_clear_flag(ov_alert, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_alert);
}
static void build_alert(void) {
    /* demo alarmScreen: tam ekran #12060a + 784x464 accent cerceveli panel */
    ov_alert = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_alert, 800, 480);
    lv_obj_set_pos(ov_alert, 0, 0);
    deck_style_bg_color(ov_alert, lv_color_hex(0x12060a), 0);
    lv_obj_set_style_bg_opa(ov_alert, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ov_alert, 0, 0);
    lv_obj_set_style_radius(ov_alert, 0, 0);
    lv_obj_set_style_pad_all(ov_alert, 0, 0);
    lv_obj_clear_flag(ov_alert, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_alert, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *box = lv_obj_create(ov_alert);
    lv_obj_set_size(box, 784, 464);
    lv_obj_set_pos(box, 8, 8);
    deck_style_bg_color(box, lv_color_hex(0x2a0c10), 0);
    /* gradient yerine dikey renk gecisi: layer tahsis etmeyen bg_grad */
    lv_obj_set_style_bg_grad_color(box, lv_color_hex(0x140609), 0);
    lv_obj_set_style_bg_grad_dir(box, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    deck_style_border_color(box, C(accent), 0);
    lv_obj_set_style_border_width(box, 2, 0);
    lv_obj_set_style_radius(box, 14, 0);
    lv_obj_set_style_pad_all(box, 0, 0);
    lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *w = mk_label(box, &lv_font_montserrat_48, C(accent),
                           LV_SYMBOL_WARNING);
    lv_obj_align(w, LV_ALIGN_TOP_MID, 0, 92);

    al_title = mk_label(box, &lv_font_montserrat_28, C(ink), "PRINTER ERROR");
    lv_obj_set_style_text_align(al_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(al_title, LV_ALIGN_TOP_MID, 0, 162);

    al_msg = mk_label(box, &lv_font_montserrat_16, C(accent2), "");
    lv_label_set_long_mode(al_msg, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(al_msg, 700);
    lv_obj_set_style_text_align(al_msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(al_msg, LV_ALIGN_TOP_MID, 0, 210);

    al_sub = mk_label(box, &lv_font_montserrat_12, C(muted),
                      "Klipper stopped. A firmware restart is required.");
    lv_obj_set_style_text_align(al_sub, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(al_sub, LV_ALIGN_TOP_MID, 0, 264);

    /* demo: 2 x 250x56 buton */
    lv_obj_t *fw = lv_button_create(box);
    lv_obj_set_size(fw, 250, 56);
    lv_obj_align(fw, LV_ALIGN_TOP_LEFT, 135, 320);
    deck_style_bg_color(fw, C(card2), 0);
    deck_style_border_color(fw, C(dang_bd), 0);
    lv_obj_set_style_border_width(fw, 1, 0);
    lv_obj_set_style_radius(fw, 12, 0);
    lv_obj_set_style_shadow_width(fw, 0, 0);
    lv_obj_add_event_cb(fw, al_fwre, LV_EVENT_CLICKED, NULL);
    lv_obj_t *fl = mk_label(fw, &lv_font_montserrat_14, C(dang_tx),
                            LV_SYMBOL_REFRESH " FIRMWARE RESTART");
    lv_obj_center(fl);

    lv_obj_t *ok = lv_button_create(box);
    lv_obj_set_size(ok, 250, 56);
    lv_obj_align(ok, LV_ALIGN_TOP_LEFT, 399, 320);
    deck_style_bg_color(ok, C(card2), 0);
    deck_style_border_color(ok, C(line), 0);
    lv_obj_set_style_border_width(ok, 1, 0);
    lv_obj_set_style_radius(ok, 12, 0);
    lv_obj_set_style_shadow_width(ok, 0, 0);
    lv_obj_add_event_cb(ok, al_ok, LV_EVENT_CLICKED, NULL);
    lv_obj_t *ol = mk_label(ok, &lv_font_montserrat_14, C(ink),
                            LV_SYMBOL_CLOSE " Dismiss");
    lv_obj_center(ol);
}

/* ============================ SCREEN SAVER ============================ */
static void saver_update(void) {
    if (!ov_saver || lv_obj_has_flag(ov_saver, LV_OBJ_FLAG_HIDDEN)) return;
    lbl_set(sv_clock, M.clock[0] ? M.clock : "--:--");
    lbl_set(sv_state, M.paused ? "Paused" : (M.printing ? "Printing" : "Ready"));
    char b[120];
    bool live = M.printing || M.paused;
    if (live) {
        lbl_set(sv_fname, M.fname[0] ? M.fname : "No print");
        snprintf(b, sizeof(b), "%d%%", M.prog);
        lbl_set(sv_prog, b);
        snprintf(b, sizeof(b), "Layer %d/%d   |   %s left",   /* no middle dot glyph in Montserrat */
                 M.layer_c, M.layer_m, M.tleft);
        lbl_set(sv_sub, b);
        if (sv_bar) lv_bar_set_value(sv_bar, M.prog, LV_ANIM_OFF);
    } else {
        lbl_set(sv_fname, M.pname[0] ? M.pname : "No print");
    }
    /* right-hand progress pair + bar only while a job exists */
    lv_obj_t *job[] = { sv_prog, sv_sub, sv_bar };
    for (int i = 0; i < 3; i++) {
        if (!job[i]) continue;
        if (live) lv_obj_clear_flag(job[i], LV_OBJ_FLAG_HIDDEN);
        else      lv_obj_add_flag(job[i], LV_OBJ_FLAG_HIDDEN);
    }
    /* heater cards: current big, "/ target" small. No target -> "off". */
    static const int hk[SV_HEAT_N] = { UI_HEAT_NOZZLE, UI_HEAT_BED, UI_HEAT_CHAMBER };
    for (int i = 0; i < SV_HEAT_N; i++) {
        int k = hk[i];
        if (M.heat_seen[k]) snprintf(b, sizeof(b), "%d\xC2\xB0", M.heat_cur[k]);
        else                snprintf(b, sizeof(b), "--");
        lbl_set(sv_hc_cur[i], b);
        if (M.heat_has[k] && M.heat_tgt[k] > 0)
            snprintf(b, sizeof(b), "/ %d\xC2\xB0", M.heat_tgt[k]);
        else
            snprintf(b, sizeof(b), "off");
        lbl_set(sv_hc_tgt[i], b);
    }
    static const int fk[SV_FAN_N] = { UI_FAN_PART, UI_FAN_AUX, UI_FAN_PB, UI_FAN_XY };
    for (int i = 0; i < SV_FAN_N; i++) {
        snprintf(b, sizeof(b), "%d%%", M.fan[fk[i]]);
        lbl_set(sv_fc_val[i], b);
    }
}
static void saver_tick(lv_timer_t *t) {
    (void)t;
    saver_update();
}
/* kaydirarak kilit acma: birakinca >=%85 ise ac, degilse geri sar */
static void sv_slide_cb(lv_event_t *e) {
    lv_obj_t *s = (lv_obj_t *)lv_event_get_target(e);
    if (lv_slider_get_value(s) >= 85) {
        lv_slider_set_value(s, 0, LV_ANIM_OFF);
        lv_obj_add_flag(ov_saver, LV_OBJ_FLAG_HIDDEN);
        lv_display_trigger_activity(NULL);
    } else {
        lv_slider_set_value(s, 0, LV_ANIM_ON);
    }
}
static void act_estop(void);   /* asagida tanimli */

/* --- link-aware E-STOP: hub kopukken buton kirmizi/kesikli olur --- */
static lv_obj_t *tb_es_btn = NULL, *tb_es_lbl = NULL;
static lv_obj_t *sv_es_btn = NULL, *sv_es_lbl = NULL;
static void estop_apply(void);

/* KILIT EKRANI STOP'U IKI DOKUNUS ISTER.
 * Sebep: buton sol UST kosede (18,16) ve kilit ekrani acikken ekran tam
 * parlak; ekrani uyandirmak/saate bakmak icin atilan bir dokunus ya da
 * GT911'in urettigi (0,0) civari hayalet nokta dogrudan M112 gonderip
 * yaziciyi kapatiyordu. Ilk dokunus butonu silahlandirir ("TAP AGAIN"),
 * 3 sn icinde gelen ikinci dokunus gonderir. Ekran uyanikken topbar'daki
 * E-STOP hala TEK dokunusta gider - orada dokunus kasitlidir. */
static lv_timer_t *sv_es_tmr = NULL;
static void sv_es_disarm(lv_timer_t *t) {
    (void)t;
    if (sv_es_tmr) { lv_timer_del(sv_es_tmr); sv_es_tmr = NULL; }
    estop_apply();                     /* etiketi link durumuna gore geri koy */
}
static void sv_estop_cb(lv_event_t *e) {
    (void)e;
    if (!sv_es_tmr) {                  /* 1. dokunus: sadece silahlandir */
        if (sv_es_lbl) lbl_set(sv_es_lbl, "TAP AGAIN");
        sv_es_tmr = lv_timer_create(sv_es_disarm, 3000, NULL);
        return;
    }
    sv_es_disarm(NULL);                /* 2. dokunus: gonder */
    act_estop();
}
static void estop_apply(void) {
    if (tb_es_btn) {
        if (M.link) {
            deck_style_bg_color(tb_es_btn, C(accent), 0);
            lv_obj_set_style_bg_opa(tb_es_btn, LV_OPA_COVER, 0);
            lv_obj_set_style_border_width(tb_es_btn, 0, 0);
            if (tb_es_lbl) {
                deck_style_text_color(tb_es_lbl, lv_color_hex(0xffffff), 0);
                lbl_set(tb_es_lbl, LV_SYMBOL_WARNING " E-STOP");
            }
        } else {
            /* kopuk: dolgu yok, kirmizi cerceve -> "bu buton su an gecersiz" */
            lv_obj_set_style_bg_opa(tb_es_btn, LV_OPA_TRANSP, 0);
            deck_style_border_color(tb_es_btn, C(dang_bd), 0);
            lv_obj_set_style_border_width(tb_es_btn, 1, 0);
            if (tb_es_lbl) {
                deck_style_text_color(tb_es_lbl, C(dang_tx), 0);
                lbl_set(tb_es_lbl, LV_SYMBOL_WARNING " NO LINK");
            }
        }
    }
    if (sv_es_btn) {
        if (M.link) {
            deck_style_bg_color(sv_es_btn, lv_color_hex(0xe23b3b), 0);
            lv_obj_set_style_bg_opa(sv_es_btn, LV_OPA_COVER, 0);
            lv_obj_set_style_border_width(sv_es_btn, 0, 0);
            if (sv_es_lbl) {
                deck_style_text_color(sv_es_lbl, lv_color_hex(0xffffff), 0);
                lbl_set(sv_es_lbl, LV_SYMBOL_WARNING " E-STOP");
            }
        } else {
            lv_obj_set_style_bg_opa(sv_es_btn, LV_OPA_TRANSP, 0);
            deck_style_border_color(sv_es_btn, lv_color_hex(0xe23b3b), 0);
            lv_obj_set_style_border_width(sv_es_btn, 2, 0);
            if (sv_es_lbl) {
                deck_style_text_color(sv_es_lbl, lv_color_hex(0xe23b3b), 0);
                lbl_set(sv_es_lbl, LV_SYMBOL_WARNING " NO LINK");
            }
        }
    }
}
/* Settings > "Slide to unlock" kapaliysa: kaydirici gizli, ekrana dokunus acar.
 * Acikken tersi. Eskiden toggle hicbir seyi degistirmiyordu (bug). */
static void sv_lock_apply(void) {
    if (!ov_saver) return;
    bool slide = (M.lock_on != 0);
    if (sv_slide) {
        if (slide) lv_obj_clear_flag(sv_slide, LV_OBJ_FLAG_HIDDEN);
        else       lv_obj_add_flag(sv_slide, LV_OBJ_FLAG_HIDDEN);
    }
    if (sv_slide_lbl) {
        if (slide) lv_obj_clear_flag(sv_slide_lbl, LV_OBJ_FLAG_HIDDEN);
        else       lv_obj_add_flag(sv_slide_lbl, LV_OBJ_FLAG_HIDDEN);
    }
    if (sv_hint) {
        if (slide) lv_obj_add_flag(sv_hint, LV_OBJ_FLAG_HIDDEN);
        else       lv_obj_clear_flag(sv_hint, LV_OBJ_FLAG_HIDDEN);
    }
}
static void sv_tap_cb(lv_event_t *e) {
    (void)e;
    if (M.lock_on) return;              /* kilit acik: sadece kaydirici acar */
    lv_obj_add_flag(ov_saver, LV_OBJ_FLAG_HIDDEN);
    lv_display_trigger_activity(NULL);
}
static void saver_show_force(void) {
    if (!ov_saver) return;
    if (!lv_obj_has_flag(ov_saver, LV_OBJ_FLAG_HIDDEN)) return;
    sv_lock_apply();
    if (sv_slide) lv_slider_set_value(sv_slide, 0, LV_ANIM_OFF);
    saver_update();
    lv_obj_clear_flag(ov_saver, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_saver);
}
void ui_saver_show(void) {
    if (!M.saver_on) return;
    saver_show_force();
}
static void build_saver(void) {
    /* Kilit ekrani: TAMAMEN GRI — tema ne olursa olsun. Tek renkli oge
     * kirmizi STOP. Cikis: slide-to-unlock (kazara dokunma acmaz). */
    ov_saver = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_saver, 800, 480);
    lv_obj_set_pos(ov_saver, 0, 0);
    deck_style_bg_color(ov_saver, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(ov_saver, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ov_saver, 0, 0);
    lv_obj_set_style_radius(ov_saver, 0, 0);
    /* BUGFIX: without this the default theme's padding (~24 px) shifted
     * every child down/right, so the fan tiles ran into the unlock slider
     * and nothing sat where the layout coordinates say. */
    lv_obj_set_style_pad_all(ov_saver, 0, 0);
    lv_obj_clear_flag(ov_saver, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_saver, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ov_saver, LV_OBJ_FLAG_CLICKABLE);   /* alti tiklanamasin */

    sv_state = lv_label_create(ov_saver);
    lv_obj_set_style_text_font(sv_state, &lv_font_montserrat_16, 0);
    deck_style_text_color(sv_state, lv_color_hex(0x8b8b93), 0);
    lv_label_set_text(sv_state, "");
    lv_obj_align(sv_state, LV_ALIGN_TOP_RIGHT, -20, 14);

    /* Clock and all numbers are drawn with real fonts — DIKKAT:
     * transform_scale KULLANMA! Olcekli cizim LVGL'de gecici bir "layer"
     * tamponu ayirir (ARGB8888, ~40-50 KB) ve 64 KB'lik LV_MEM havuzunda bu
     * tahsis basarisiz olunca LV_ASSERT_MALLOC -> while(1): ekran donar.
     * Every size used below (48/22/16/14) is already enabled in lv_conf.h. */

    /* ── top row: clock + filename (left), progress % + layer/eta (right) ── */
    sv_clock = mk_label(ov_saver, &lv_font_montserrat_48, lv_color_hex(0xdcdce2), "--:--");
    lv_obj_align(sv_clock, LV_ALIGN_TOP_LEFT, 60, 82);

    sv_fname = mk_label(ov_saver, &lv_font_montserrat_16, lv_color_hex(0x63636b), "");
    lv_label_set_long_mode(sv_fname, LV_LABEL_LONG_DOT);
    lv_obj_set_width(sv_fname, 400);
    lv_obj_align(sv_fname, LV_ALIGN_TOP_LEFT, 60, 142);

    sv_prog = mk_label(ov_saver, &lv_font_montserrat_48, lv_color_hex(0xdcdce2), "0%");
    lv_obj_align(sv_prog, LV_ALIGN_TOP_RIGHT, -60, 82);

    sv_sub = mk_label(ov_saver, &lv_font_montserrat_16, lv_color_hex(0x63636b), "");
    lv_obj_align(sv_sub, LV_ALIGN_TOP_RIGHT, -60, 142);

    /* full-width thin progress line under the top row */
    sv_bar = lv_bar_create(ov_saver);
    lv_bar_set_range(sv_bar, 0, 100);
    lv_obj_set_size(sv_bar, 680, 6);
    lv_obj_align(sv_bar, LV_ALIGN_TOP_MID, 0, 173);
    deck_style_bg_color(sv_bar, lv_color_hex(0x26262a), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sv_bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(sv_bar, 3, LV_PART_MAIN);
    deck_style_bg_color(sv_bar, lv_color_hex(0xc9c9d0), LV_PART_INDICATOR);
    lv_obj_set_style_radius(sv_bar, 3, LV_PART_INDICATOR);
    lv_obj_add_flag(sv_bar, LV_OBJ_FLAG_HIDDEN);

    /* ── heater cards: 3 x 220x112, gap 20, centred ─────────────────────── */
    {
        static const char *hname[SV_HEAT_N] = { "NOZZLE", "BED", "CHAMBER" };
        const int cw = 220, chh = 112, gap = 20, y0 = 200;
        const int x0 = (800 - (SV_HEAT_N * cw + (SV_HEAT_N - 1) * gap)) / 2;
        for (int i = 0; i < SV_HEAT_N; i++) {
            lv_obj_t *c = lv_obj_create(ov_saver);
            lv_obj_set_size(c, cw, chh);
            lv_obj_set_pos(c, x0 + i * (cw + gap), y0);
            deck_style_bg_color(c, lv_color_hex(0x17171b), 0);
            lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
            deck_style_border_color(c, lv_color_hex(0x2a2a30), 0);
            lv_obj_set_style_border_width(c, 1, 0);
            lv_obj_set_style_radius(c, 14, 0);
            lv_obj_set_style_pad_all(c, 0, 0);
            lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_t *l = mk_label(c, &lv_font_montserrat_14, lv_color_hex(0x8b8b93), hname[i]);
            lv_obj_align(l, LV_ALIGN_TOP_LEFT, 18, 14);
            sv_hc_cur[i] = mk_label(c, &lv_font_montserrat_48, lv_color_hex(0xdcdce2), "--");
            lv_obj_align(sv_hc_cur[i], LV_ALIGN_BOTTOM_LEFT, 18, -14);
            sv_hc_tgt[i] = mk_label(c, &lv_font_montserrat_22, lv_color_hex(0x63636b), "off");
            lv_obj_align(sv_hc_tgt[i], LV_ALIGN_BOTTOM_RIGHT, -18, -18);
        }
    }

    /* ── fan tiles: 4 x 160x44, gap 16, centred ──────────────────────────── */
    {
        static const char *fname_[SV_FAN_N] = { "Part", "Aux", "Other", "Other" };
        const int fw = 160, fh = 44, gap = 16, y0 = 334;
        const int x0 = (800 - (SV_FAN_N * fw + (SV_FAN_N - 1) * gap)) / 2;
        for (int i = 0; i < SV_FAN_N; i++) {
            lv_obj_t *c = lv_obj_create(ov_saver);
            lv_obj_set_size(c, fw, fh);
            lv_obj_set_pos(c, x0 + i * (fw + gap), y0);
            deck_style_bg_color(c, lv_color_hex(0x0f0f12), 0);
            lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
            deck_style_border_color(c, lv_color_hex(0x2a2a30), 0);
            lv_obj_set_style_border_width(c, 1, 0);
            lv_obj_set_style_radius(c, 10, 0);
            lv_obj_set_style_pad_all(c, 0, 0);
            lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_t *l = mk_label(c, &lv_font_montserrat_14, lv_color_hex(0x8b8b93), M.fan_names[i][0]?M.fan_names[i]:fname_[i]);
            lv_obj_set_width(l,90);lv_label_set_long_mode(l,LV_LABEL_LONG_DOT);
            lv_obj_align(l, LV_ALIGN_LEFT_MID, 14, 0);
            sv_fc_val[i] = mk_label(c, &lv_font_montserrat_22, lv_color_hex(0xc9c9d0), "0%");
            lv_obj_align(sv_fc_val[i], LV_ALIGN_RIGHT_MID, -14, 0);
        }
    }

    /* KIRMIZI STOP — kilit ekranindaki tek renkli oge (M112) */
    lv_obj_t *es = lv_button_create(ov_saver);
    lv_obj_set_size(es, 150, 46);
    lv_obj_align(es, LV_ALIGN_TOP_LEFT, 18, 16);
    deck_style_bg_color(es, lv_color_hex(0xe23b3b), 0);
    lv_obj_set_style_radius(es, 12, 0);
    lv_obj_set_style_shadow_width(es, 0, 0);
    lv_obj_add_event_cb(es, sv_estop_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *el = mk_label(es, &lv_font_montserrat_16,
                            lv_color_hex(0xffffff), LV_SYMBOL_WARNING " E-STOP");
    lv_obj_center(el);
    sv_es_btn = es; sv_es_lbl = el;
    estop_apply();

    /* slide-to-unlock */
    sv_slide = lv_slider_create(ov_saver);
    lv_slider_set_range(sv_slide, 0, 100);
    lv_slider_set_value(sv_slide, 0, LV_ANIM_OFF);
    /* fiziksel olcu: 7" 800x480 panelde piksel adimi 0.1905 mm
     * -> 1 mm = 5.25 px.  50 mm uzunluk = 262 px, boy 10 mm = 52 px. */
    lv_obj_set_size(sv_slide, 262, 52);
    lv_obj_align(sv_slide, LV_ALIGN_BOTTOM_MID, 0, -28);
    deck_style_bg_color(sv_slide, lv_color_hex(0x17171b), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(sv_slide, LV_OPA_COVER, LV_PART_MAIN);
    deck_style_border_color(sv_slide, lv_color_hex(0x2a2a30), LV_PART_MAIN);
    lv_obj_set_style_border_width(sv_slide, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(sv_slide, 26, LV_PART_MAIN);
    deck_style_bg_color(sv_slide, lv_color_hex(0x26262c), LV_PART_INDICATOR);
    lv_obj_set_style_radius(sv_slide, 26, LV_PART_INDICATOR);
    /* Topuz raydan tasmasin: LVGL topuzu deger noktasina ORTALAR, yani
     * %0'da yarisi solda kalir. Cozum MAIN'e yatay pad vermek — gosterge
     * araligi topuz yaricapi kadar iceri girer, topuz hep ray icinde. */
    lv_obj_set_style_pad_hor(sv_slide, 26, LV_PART_MAIN);
    deck_style_bg_color(sv_slide, lv_color_hex(0x4a4a52), LV_PART_KNOB);
    deck_style_border_color(sv_slide, lv_color_hex(0x63636b), LV_PART_KNOB);
    lv_obj_set_style_border_width(sv_slide, 1, LV_PART_KNOB);
    lv_obj_set_style_pad_all(sv_slide, 0, LV_PART_KNOB);
    lv_obj_set_style_radius(sv_slide, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_add_event_cb(sv_slide, sv_slide_cb, LV_EVENT_RELEASED, NULL);
    /* yazi rayin ICINDE: topuz solda dururken ustune binmesin diye
     * merkezden biraz saga kaydirildi. Label tiklanabilir degil, dokunus
     * altindaki slider'a gider. */
    lv_obj_t *sl = mk_label(ov_saver, &lv_font_montserrat_14,
                            lv_color_hex(0x7a7a83), "slide to unlock  " LV_SYMBOL_RIGHT);
    lv_obj_align_to(sl, sv_slide, LV_ALIGN_CENTER, 12, 0);
    sv_slide_lbl = sl;

    /* "Slide to unlock" kapaliyken kaydirici gizlenir, ekrana dokunmak acar */
    sv_hint = mk_label(ov_saver, &lv_font_montserrat_14,
                       lv_color_hex(0x7a7a83), "tap to unlock");
    lv_obj_align(sv_hint, LV_ALIGN_BOTTOM_MID, 0, -40);
    lv_obj_add_flag(sv_hint, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ov_saver, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ov_saver, sv_tap_cb, LV_EVENT_CLICKED, NULL);
    sv_lock_apply();

    if (saver_tm) lv_timer_del(saver_tm);
    saver_tm = lv_timer_create(saver_tick, 1000, NULL);
}
void ui_set_clock(const char *hhmm) {
    if (!hhmm) return;
    if (strcmp(M.clock, hhmm) == 0) return;
    strlcpy(M.clock, hhmm, sizeof(M.clock));
    saver_update();
}

/* ============================ THUMBNAIL ============================ */
bool ui_thumb_begin(int w, int h, int chunks) {
    if (w != TH_W || h != TH_H || chunks <= 0 ||
        chunks > (int)(sizeof(thumb_px) / TH_CHUNK) + 1)
        return false;
    th_total = chunks;
    th_got = 0;
    memset(thumb_px, 0, sizeof(thumb_px));
    return true;
}
void ui_thumb_chunk(int idx, const uint8_t *data, int len) {
    if (idx < 0 || idx >= th_total || len <= 0) return;
    size_t off = (size_t)idx * TH_CHUNK;
    if (off >= sizeof(thumb_px)) return;
    size_t n = (size_t)len;
    if (off + n > sizeof(thumb_px)) n = sizeof(thumb_px) - off;
    memcpy(thumb_px + off, data, n);
    th_got++;
}
static void thumb_attach(void) {
    if (!h_thumb) return;
    memset(&thumb_dsc, 0, sizeof(thumb_dsc));
    thumb_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    thumb_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    thumb_dsc.header.w = TH_W;
    thumb_dsc.header.h = TH_H;
    thumb_dsc.header.stride = TH_W * 2;
    thumb_dsc.data_size = sizeof(thumb_px);
    thumb_dsc.data = thumb_px;
    lv_image_cache_drop(&thumb_dsc);
    lv_image_set_src(h_thumb, &thumb_dsc);
    lv_obj_clear_flag(h_thumb, LV_OBJ_FLAG_HIDDEN);
    if (h_thumb_ph) lv_obj_add_flag(h_thumb_ph, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(h_thumb);
}
bool ui_thumb_end(void) {
    if (th_total <= 0 || th_got < th_total) {
        th_total = 0;
        return false;
    }
    thumb_valid = true;
    th_total = 0;
    thumb_attach();
    return true;
}
void ui_thumb_clear(void) {
    thumb_valid = false;
    th_total = 0;
    if (h_thumb) lv_obj_add_flag(h_thumb, LV_OBJ_FLAG_HIDDEN);
    if (h_thumb_ph) lv_obj_clear_flag(h_thumb_ph, LV_OBJ_FLAG_HIDDEN);
}

/* ============================ CONFIRM POPUP ============================ */
static uint32_t cf_opened_at;
static void cf_yes(lv_event_t *e) {
    (void)e;
    if (!deck_input_press_after(cf_opened_at)) return;
    void (*a)(void) = cf_action;
    cf_action = NULL;
    lv_obj_add_flag(ov_confirm, LV_OBJ_FLAG_HIDDEN);
    if (a) a();
}
static void cf_no(lv_event_t *e) {
    (void)e;
    cf_action = NULL;
    lv_obj_add_flag(ov_confirm, LV_OBJ_FLAG_HIDDEN);
}
static void show_confirm(const char *msg, void (*action)(void)) {
    cf_opened_at = lv_tick_get();
    cf_action = action;
    lbl_set(cf_msg, msg);
    lv_obj_clear_flag(ov_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_confirm);
}
static void build_confirm(void) {
    ov_confirm = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_confirm, 800, 480);
    lv_obj_set_pos(ov_confirm, 0, 0);
    deck_style_bg_color(ov_confirm, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(ov_confirm, LV_OPA_60, 0);
    lv_obj_set_style_border_width(ov_confirm, 0, 0);
    lv_obj_set_style_radius(ov_confirm, 0, 0);
    lv_obj_clear_flag(ov_confirm, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_confirm, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *box = mk_card(ov_confirm);
    lv_obj_set_size(box, 420, 200);
    lv_obj_center(box);
    lv_obj_set_style_radius(box, 16, 0);

    cf_msg = mk_label(box, &lv_font_montserrat_20, C(ink), "?");
    lv_label_set_long_mode(cf_msg, LV_LABEL_LONG_WRAP);   /* uzun dosya adi sarilsin */
    lv_obj_set_width(cf_msg, 388);
    lv_obj_set_style_text_align(cf_msg, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(cf_msg, LV_ALIGN_TOP_MID, 0, 12);

    lv_obj_t *yes = lv_button_create(box);
    lv_obj_set_size(yes, 180, 64);
    lv_obj_align(yes, LV_ALIGN_BOTTOM_LEFT, 4, -4);
    deck_style_bg_color(yes, lv_color_hex(0xC0392B), 0);
    lv_obj_set_style_radius(yes, 12, 0);
    lv_obj_set_style_shadow_width(yes, 0, 0);
    lv_obj_add_event_cb(yes, cf_yes, LV_EVENT_CLICKED, NULL);
    lv_obj_t *yl = mk_label(yes, &lv_font_montserrat_16,
                            lv_color_hex(0xffffff), "Yes");
    lv_obj_center(yl);

    lv_obj_t *no = lv_button_create(box);
    lv_obj_set_size(no, 180, 64);
    lv_obj_align(no, LV_ALIGN_BOTTOM_RIGHT, -4, -4);
    deck_style_bg_color(no, C(chip), 0);
    lv_obj_set_style_radius(no, 12, 0);
    lv_obj_set_style_shadow_width(no, 0, 0);
    lv_obj_add_event_cb(no, cf_no, LV_EVENT_CLICKED, NULL);
    lv_obj_t *nl = mk_label(no, &lv_font_montserrat_16, C(ink), "No");
    lv_obj_center(nl);
}

/* ============================ NUMPAD OVERLAY ============================ */
static void np_show_val(void) {
    lbl_set(np_val, np_buf[0] ? np_buf : "--");
}
static void np_cur_str(int ctx, char *b, size_t n) {
    switch (ctx) {
    case NP_NOZZLE:  snprintf(b, n, "current %d C",    M.heat_cur[UI_HEAT_NOZZLE]);  break;
    case NP_BED:     snprintf(b, n, "current %d C",    M.heat_cur[UI_HEAT_BED]);     break;
    case NP_CHAMBER: snprintf(b, n, "current %d C",    M.heat_cur[UI_HEAT_CHAMBER]); break;
    case NP_EXTSPD:  snprintf(b, n, "current %d mm/s", M.ext_speed);                 break;
    case NP_SPEED:   snprintf(b, n, "current %d %%",   M.speed);                     break;
    case NP_FLOW:    snprintf(b, n, "current %d %%",   M.flow);                      break;
    case NP_PART:    snprintf(b, n, "current %d %%",   M.fan[UI_FAN_PART]);          break;
    case NP_AUX:     snprintf(b, n, "current %d %%",   M.fan[UI_FAN_AUX]);           break;
    case NP_IP:      snprintf(b, n, "current %s",      M.w_ip);                      break;
    case NP_PORT:    snprintf(b, n, "current %d",      M.w_port);                    break;
    default:         b[0] = '\0';                                                    break;
    }
}
static void np_open(int ctx) {
    if (ctx < 0 || ctx >= NP_N) ctx = NP_NOZZLE;
    np_ctx   = ctx;
    np_fresh = true;
    np_buf[0] = '\0';                    /* demo: bos baslar, "--" gosterir */
    const np_spec_t *s = &NPS[ctx];

    lbl_set(np_title, s->t);
    if (np_max_lbl) {
        if (s->dot)      lbl_set(np_max_lbl, "IPv4 / hostname");
        else if (s->max) lbl_fmt(np_max_lbl, "max %d %s", s->max, s->u);
        else             lbl_set(np_max_lbl, "");
    }
    if (np_unit_lbl) lbl_set(np_unit_lbl, s->u);
    if (np_cur_lbl) {
        char cb[48];
        np_cur_str(ctx, cb, sizeof(cb));
        lbl_set(np_cur_lbl, cb);
    }
    for (int i = 0; i < 4; i++)
        if (np_pre_lbl[i]) lbl_set(np_pre_lbl[i], s->pre[i]);
    /* demo: IP/hostname baglaminda backspace yerine nokta tusu */
    if (np_del_lbl) lbl_set(np_del_lbl, s->dot ? "." : LV_SYMBOL_BACKSPACE);

    /* alt sira: OFF sadece isitici/fan baglamlarinda anlamli.
     * OFF gizliyse CANCEL tum genisligi kaplar. */
    if (np_off_btn) {
        if (s->off) lv_obj_clear_flag(np_off_btn, LV_OBJ_FLAG_HIDDEN);
        else        lv_obj_add_flag(np_off_btn, LV_OBJ_FLAG_HIDDEN);
    }
    if (np_cancel_btn) lv_obj_set_width(np_cancel_btn, s->off ? 284 : 432);

    np_show_val();
    lv_obj_clear_flag(ov_np, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_np);
}
static void np_close(void) { lv_obj_add_flag(ov_np, LV_OBJ_FLAG_HIDDEN); }

static void np_send(int off) {
    const np_spec_t *s = &NPS[np_ctx];
    if (!off && !np_buf[0]) { np_close(); return; }   /* demo: bos -> sadece kapat */
    if (off) strcpy(np_buf, "0");

    int  v = atoi(np_buf);
    char g[40];
    if (s->max && v > s->max) v = s->max;
    if (v < 0) v = 0;

    switch (np_ctx) {
    case NP_NOZZLE:
        snprintf(g, sizeof(g), "M104 S%d", v); deck_gcode(g);
        ui_toast(off ? "Nozzle off" : "Nozzle target set");
        break;
    case NP_BED:
        snprintf(g, sizeof(g), "M140 S%d", v); deck_gcode(g);
        ui_toast(off ? "Bed off" : "Bed target set");
        break;
    case NP_CHAMBER:
        snprintf(g, sizeof(g), "M141 S%d", v); deck_gcode(g);
        ui_toast(off ? "Chamber off" : "Chamber target set");
        break;
    case NP_EXTSPD:
        if (v < 1) v = 1;
        M.ext_speed = v;
        if (m_spd_lbl) lbl_fmt(m_spd_lbl, "%d mm/s", M.ext_speed);
        ui_toast("Extrusion speed set");
        break;
    case NP_SPEED:
        if (v < 10) v = 10;
        snprintf(g, sizeof(g), "M220 S%d", v); deck_gcode(g);
        ui_set_speed(v);
        ui_toast("Speed factor set");
        break;
    case NP_FLOW:
        if (v < 10) v = 10;
        snprintf(g, sizeof(g), "M221 S%d", v); deck_gcode(g);
        ui_set_flow(v);
        ui_toast("Flow factor set");
        break;
    case NP_PART:
        snprintf(g, sizeof(g), "M106 S%d", (int)(v * 2.55f + 0.5f));
        deck_gcode(g);
        ui_set_fan(UI_FAN_PART, v);
        ui_toast(off ? "Part fan off" : "Part fan set");
        break;
    case NP_AUX:
        snprintf(g, sizeof(g), "M106 P2 S%d", (int)(v * 2.55f + 0.5f));
        deck_gcode(g);
        ui_set_fan(UI_FAN_AUX, v);
        ui_toast(off ? "Aux fan off" : "Aux fan set");
        break;
    case NP_IP:
        strlcpy(M.w_ip, np_buf, sizeof(M.w_ip));
        ui_toast("Moonraker IP set");
        break;
    case NP_PORT:
        if (v <= 0 || v > 65535) v = 7125;
        M.w_port = v;
        ui_toast("Moonraker port set");
        break;
    }
    np_close();
}
static void np_ok_cb(lv_event_t *e)     { (void)e; np_send(0); }
static void np_cancel_cb(lv_event_t *e) { (void)e; np_close(); }
static void np_off_cb(lv_event_t *e)    { (void)e; np_send(1); }

static void np_key_cb(lv_event_t *e) {
    const char *t = (const char *)lv_event_get_user_data(e);
    if (!t) return;
    const np_spec_t *s = &NPS[np_ctx];
    size_t lim = s->dot ? 15 : 5;
    if (strcmp(t, "del") == 0 && s->dot) {
        if (np_fresh) { np_buf[0] = '\0'; np_fresh = false; }
        if (strlen(np_buf) + 1 <= lim) strcat(np_buf, ".");
    } else if (strcmp(t, "del") == 0) {
        size_t n = strlen(np_buf);
        if (n) np_buf[n - 1] = '\0';
    } else {
        if (np_fresh) { np_buf[0] = '\0'; np_fresh = false; }
        if (strlen(np_buf) + strlen(t) <= lim) strcat(np_buf, t);
    }
    np_fresh = false;
    np_show_val();
}
/* hazir deger: OFF -> 0, digerleri dogrudan gonderilir (demo padPre) */
static void np_pre_cb(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (i < 0 || i > 3) return;
    const char *x = NPS[np_ctx].pre[i];
    int off = (strcmp(x, "OFF") == 0);
    strlcpy(np_buf, off ? "0" : x, sizeof(np_buf));
    np_show_val();
    np_send(off);
}

static void build_numpad(void) {
    /* demo: tam ekran scrim + (170,20,460,346) kart */
    ov_np = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_np, 800, 480);
    lv_obj_set_pos(ov_np, 0, 0);
    deck_style_bg_color(ov_np, lv_color_hex(0x0a0a0c), 0);
    lv_obj_set_style_bg_opa(ov_np, 216, 0);
    lv_obj_set_style_border_width(ov_np, 0, 0);
    lv_obj_set_style_radius(ov_np, 0, 0);
    lv_obj_set_style_pad_all(ov_np, 0, 0);
    lv_obj_clear_flag(ov_np, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_np, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(ov_np, np_cancel_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cd = lv_obj_create(ov_np);
    lv_obj_set_size(cd, 460, 392);   /* +46: alt sirada OFF / CANCEL */
    lv_obj_set_pos(cd, 170, 20);
    deck_style_bg_color(cd, C(card), 0);
    lv_obj_set_style_bg_opa(cd, LV_OPA_COVER, 0);
    deck_style_border_color(cd, C(line), 0);
    lv_obj_set_style_border_width(cd, 1, 0);
    lv_obj_set_style_radius(cd, 10, 0);
    lv_obj_set_style_pad_all(cd, 0, 0);
    lv_obj_clear_flag(cd, LV_OBJ_FLAG_SCROLLABLE);

    np_title   = T(cd, 14, 12, &lv_font_montserrat_14, C(ink), "");
    np_max_lbl = TR(cd, 180, 15, 236, &lv_font_montserrat_12, C(muted), "");

    /* --- deger kutusu: 24 px accent deger + birim + sagda "current ..." --- */
    lv_obj_t *vb = mk_box(cd, 14, 41, 432, 52, true);
    np_val      = T(vb, 14, 11, &lv_font_montserrat_28, C(accent), "--");
    np_unit_lbl = T(vb, 110, 22, &lv_font_montserrat_12, C(muted), "");
    np_cur_lbl  = TR(vb, 200, 20, 218, &lv_font_montserrat_12, C(dim), "");

    /* --- hazir degerler (demo: 4 x .b sm, h32) --- */
    for (int i = 0; i < 4; i++) {
        lv_obj_t *b = mk_btn(cd, 14 + i * 110, 102, 102, 32, "", BK_DEF,
                             &lv_font_montserrat_12, np_pre_cb,
                             (void *)(intptr_t)i);
        np_pre_lbl[i] = lv_obj_get_child(b, 0);
    }

    /* --- tus izgarasi 3x4: 1..9 / del 0 OK (OK izgaranin icinde) --- */
    static const char *keys[12] = { "1", "2", "3", "4", "5", "6",
                                    "7", "8", "9", "del", "0", "OK" };
    for (int i = 0; i < 12; i++) {
        int x = 14 + (i % 3) * 146;
        int y = 146 + (i / 3) * 46;
        const char *k = keys[i];
        if (strcmp(k, "OK") == 0) {
            mk_btn(cd, x, y, 138, 38, "OK", BK_PRI,
                   &lv_font_montserrat_16, np_ok_cb, NULL);
        } else if (strcmp(k, "del") == 0) {
            lv_obj_t *db = mk_btn(cd, x, y, 138, 38, LV_SYMBOL_BACKSPACE,
                                  BK_DEF, &lv_font_montserrat_16,
                                  np_key_cb, (void *)"del");
            np_del_lbl = lv_obj_get_child(db, 0);
        } else {
            mk_btn(cd, x, y, 138, 38, k, BK_DEF,
                   &lv_font_montserrat_16, np_key_cb, (void *)k);
        }
    }

    /* --- alt sira: CANCEL (+ isitici/fan baglaminda OFF) --- */
    np_cancel_btn = mk_btn(cd, 14, 330, 284, 38, "CANCEL", BK_DEF,
                           &lv_font_montserrat_16, np_cancel_cb, NULL);
    np_off_btn    = mk_btn(cd, 306, 330, 138, 38, "OFF", BK_DAN,
                           &lv_font_montserrat_16, np_off_cb, NULL);

    /* demo: sag ustte 26x26 seffaf kapatma */
    lv_obj_t *xb = mk_btn(cd, 400, 4, 52, 40, LV_SYMBOL_CLOSE, BK_GHOST,
                          &lv_font_montserrat_16, np_cancel_cb, NULL);
    lv_obj_set_style_border_width(xb, 0, 0);
    lv_obj_set_style_bg_opa(xb, LV_OPA_TRANSP, 0);
}

/* ============================ SPEED POPUP ============================ */
static void sp_pick_cb(lv_event_t *e) {
    int pct = (int)(intptr_t)lv_event_get_user_data(e);
    char g[20];
    snprintf(g, sizeof(g), "M220 S%d", pct);
    deck_gcode(g);
    char m[28];
    snprintf(m, sizeof(m), "Speed -> %d%%", pct);
    ui_toast(m);
    lv_obj_add_flag(ov_speed, LV_OBJ_FLAG_HIDDEN);
}
static void sp_bg_cb(lv_event_t *e) {
    (void)e;
    lv_obj_add_flag(ov_speed, LV_OBJ_FLAG_HIDDEN);
}
static void sp_open_cb(lv_event_t *e) {
    (void)e;
    lv_obj_clear_flag(ov_speed, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_speed);
}
static void build_speed_popup(void) {
    ov_speed = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_speed, 800, 480);
    lv_obj_set_pos(ov_speed, 0, 0);
    deck_style_bg_color(ov_speed, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(ov_speed, LV_OPA_50, 0);
    lv_obj_set_style_border_width(ov_speed, 0, 0);
    lv_obj_set_style_radius(ov_speed, 0, 0);
    lv_obj_clear_flag(ov_speed, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_speed, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ov_speed, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ov_speed, sp_bg_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *box = mk_card(ov_speed);
    lv_obj_set_size(box, 340, 340);
    lv_obj_center(box);
    lv_obj_set_style_radius(box, 16, 0);
    lv_obj_set_style_pad_all(box, 14, 0);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(box, 8, 0);

    lv_obj_t *head = mk_label(box, &lv_font_montserrat_16, C(ink),
                              "Print Speed");
    (void)head;

    static const struct { const char *nm; int pct; } opts[4] = {
        { "Slow", 60 }, { "Normal", 100 }, { "Sport", 150 }, { "Extreme", 200 },
    };
    for (int i = 0; i < 4; i++) {
        lv_obj_t *r = lv_button_create(box);
        lv_obj_set_size(r, LV_PCT(100), 56);
        deck_style_bg_color(r, C(card2), 0);
        deck_style_border_color(r, C(line), 0);
        lv_obj_set_style_border_width(r, 1, 0);
        lv_obj_set_style_radius(r, 12, 0);
        lv_obj_set_style_shadow_width(r, 0, 0);
        deck_style_bg_color(r, C(sel), LV_STATE_PRESSED);
        lv_obj_add_event_cb(r, sp_pick_cb, LV_EVENT_CLICKED,
                            (void *)(intptr_t)opts[i].pct);
        lv_obj_t *n = mk_label(r, &lv_font_montserrat_16, C(ink), opts[i].nm);
        lv_obj_align(n, LV_ALIGN_LEFT_MID, 8, 0);
        char pb[8];
        snprintf(pb, sizeof(pb), "%d%%", opts[i].pct);
        lv_obj_t *p = mk_label(r, &lv_font_montserrat_16, C(muted), pb);
        lv_obj_align(p, LV_ALIGN_RIGHT_MID, -8, 0);
    }
}

/* ============================ GCODE KISA YOLLARI ============================ */
/* link yoksa M112 paketi hic gonderilmiyor -> sahte "gonderildi" toast'i yok */
static void act_estop(void) {
    if (!deck_estop()) { ui_toast(LV_SYMBOL_WARNING " NO LINK - E-STOP NOT SENT"); return; }
    ui_toast("EMERGENCY STOP");
}
static void act_cancel(void)     { deck_gcode("CANCEL_PRINT"); ui_toast("Cancel print"); }
static void act_fw_restart(void) { deck_gcode("FIRMWARE_RESTART"); ui_toast("Firmware restart"); }
static void act_krestart(void)   { deck_gcode("RESTART"); ui_toast("Klipper restart"); }
static void act_shutdown(void)   { deck_gcode("SHUTDOWN_MACHINE"); ui_toast("Shutting down..."); }
static void act_reboot(void)     { deck_gcode("REBOOT_MACHINE"); ui_toast("Rebooting Pi..."); }
static void act_bedmesh(void)    { deck_gcode("BED_MESH_CALIBRATE"); ui_toast("Bed mesh..."); }
static void act_pid(void)        { deck_gcode("PID_CALIBRATE HEATER=extruder TARGET=220"); ui_toast("PID tune..."); }
static void act_zcal(void)       { deck_gcode("G28 Z"); ui_toast("Homing Z"); }

/* E-STOP ONAYSIZ: amaci aninda durdurmak. Bridge M112'yi kuyruga sokmadan
 * invoke_shutdown ile isler (makro ortasinda bile keser). */
static void cb_estop(lv_event_t *e)   { (void)e; act_estop(); }
static void cb_stop(lv_event_t *e)    { (void)e; show_confirm("Cancel this print?", act_cancel); }
static void cb_fwre(lv_event_t *e)    { (void)e; show_confirm("Firmware Restart?", act_fw_restart); }
static void cb_kres(lv_event_t *e)    { (void)e; show_confirm("Restart Klipper?", act_krestart); }
static void cb_shut(lv_event_t *e)    { (void)e; show_confirm("Shutdown Pi?", act_shutdown); }
static void cb_reboot(lv_event_t *e)  { (void)e; show_confirm("Reboot Pi?", act_reboot); }
static void cb_mesh(lv_event_t *e)    { (void)e; show_confirm("Run Bed Mesh?", act_bedmesh); }
static void cb_pid(lv_event_t *e)     { (void)e; show_confirm("PID tune nozzle @220C?", act_pid); }
static void cb_zcal(lv_event_t *e)    { (void)e; show_confirm("Home Z axis?", act_zcal); }

static void cb_pause(lv_event_t *e) {
    (void)e;
    if (M.paused)         { deck_gcode("RESUME"); ui_toast("Resume"); }
    else if (M.printing)  { deck_gcode("PAUSE");  ui_toast("Pause");  }
    else                    ui_toast("Not printing");
}
static void act_home(void) { deck_gcode("G28"); ui_toast("Homing"); }
static void cb_home(lv_event_t *e) { (void)e; show_confirm("Home all axes?\nAre you sure?", act_home); }
static void act_ztilt(void) { deck_gcode("Z_TILT_ADJUST"); ui_toast("Z-Tilt"); }
static void cb_ztilt(lv_event_t *e) { (void)e; show_confirm("Z-Tilt? Are you sure?", act_ztilt); }
static void act_moff(void) { deck_gcode("M84"); ui_toast("Motors off"); }
static void cb_moff(lv_event_t *e) { (void)e; show_confirm("Motors off? Are you sure?", act_moff); }
static void act_origin(void) { deck_gcode("SET_KINEMATIC_POSITION X=0 Y=0 Z=0"); ui_toast("Origin 0,0,0"); }
static void cb_origin(lv_event_t *e) { (void)e; show_confirm("Origin 0,0,0? Are you sure?", act_origin); }
/* Kasa ledi: eskiden _EB_CASE_LIGHT_TOGGLE makrosu cagriliyordu, ama
 * esp_bridge artik '_' ile baslayan ic makrolari node'lara kapatiyor
 * (allow_private_macros: False). SET_PIN kasitli olarak acik birakildigi
 * icin dogrudan onu suruyoruz; mevcut durumu pin.<ad> yayininda zaten
 * biliyoruz, yani toggle'i burada hesaplayabiliyoruz. */
static void case_light_set(bool on) {
    char g[64];
    snprintf(g, sizeof(g), "DECK_LIGHT %d", on ? 1 : 0);
    deck_gcode(g);
}
static void cb_led(lv_event_t *e)     { (void)e; case_light_set(!M.led_on); ui_toast(M.led_on ? "Case LED off" : "Case LED on"); }
static void act_cooldown(void)        { deck_gcode("TURN_OFF_HEATERS"); ui_toast("Cooldown - heaters off"); }
static void cb_cooldown(lv_event_t *e){ (void)e; show_confirm("Turn off all heaters?", act_cooldown); }
static void saver_show_force(void);
static void cb_lock(lv_event_t *e)    { (void)e; saver_show_force(); }
static void cb_np_nozzle(lv_event_t *e)  { (void)e; np_open(NP_NOZZLE); }
static void cb_np_bed(lv_event_t *e)     { (void)e; np_open(NP_BED); }
static void cb_np_chamber(lv_event_t *e) { (void)e; np_open(NP_CHAMBER); }
static void cb_np_extspd(lv_event_t *e)  { (void)e; np_open(NP_EXTSPD); }
static void cb_np_flow(lv_event_t *e)    { (void)e; np_open(NP_FLOW); }
static void cb_ch_off(lv_event_t *e)     { (void)e; deck_gcode("M141 S0"); ui_toast("Chamber heater off"); }

static void cb_fan_part(lv_event_t *e) {
    lv_obj_t *s = (lv_obj_t *)lv_event_get_target(e);
    int pct = (int)lv_slider_get_value(s);
    char g[20];
    snprintf(g, sizeof(g), "M106 S%d", (int)(pct * 2.55f + 0.5f));
    deck_gcode(g);
    char m[24]; snprintf(m, sizeof(m), "Part fan -> %d%%", pct);
    ui_toast(m);
}
static void cb_fan_aux(lv_event_t *e) {
    lv_obj_t *s = (lv_obj_t *)lv_event_get_target(e);
    int pct = (int)lv_slider_get_value(s);
    char g[24];
    snprintf(g, sizeof(g), "M106 P2 S%d", (int)(pct * 2.55f + 0.5f));
    deck_gcode(g);
    char m[24]; snprintf(m, sizeof(m), "Aux fan -> %d%%", pct);
    ui_toast(m);
}

/* ============================ SAYFA GECISI ============================ */
/* ============================ SAYFA GECISI ============================ */
/* demo PARENT haritasi: alt sayfalar ust sekmeyi isaretli tutar */
static void apply_nav_colors(void) {
    int hl = cur_page;
    if (cur_page == PG_EXCL)     hl = PG_HOME;
    if (cur_page == PG_SPOOL)    hl = PG_HOME;
    if (cur_page == PG_WIFI)     hl = PG_SET;
    if (cur_page == PG_HEALTH)   hl = PG_SET;
    if (cur_page == PG_HUB)      hl = PG_SET;
    if (cur_page == PG_DIAG)     hl = PG_MOVE;
    if (cur_page == PG_PREPRINT) hl = PG_FILES;
    if (cur_page == PG_QUEUE)    hl = PG_FILES;
    for (int i = 0; i < 7; i++) {
        bool on = (hl == i);
        deck_style_bg_color(navbtn[i], on ? C(sel) : C(bar), 0);
        lv_obj_set_style_bg_opa(navbtn[i], LV_OPA_COVER, 0);
        lv_color_t c = on ? C(accent) : C(muted);
        deck_style_text_color(navico[i], c, 0);
        deck_style_text_color(navlbl[i], c, 0);
    }
}
/* sayfa yikilirken TUM ilgili widget isaretcileri NULL'lanmali (setterlar
 * NULL-guard'li; sarkan isaretci = cokme). */
static void nullify_page(int idx) {
    switch (idx) {
    case PG_HOME:
        h_hero=h_idle=NULL;h_layout_active=-1;
        for(int i=0;i<5;++i) h_tiles[i]=NULL;
        for(int i=0;i<2;++i){h_other_fans[i]=NULL;h_other_names[i]=NULL;}
        h_file = h_pct = h_pct_sym = h_bar = h_meta_layer = h_meta_left = NULL;
        h_meta_fil = h_meta_speed = h_meta_flow = NULL;
        h_pause = h_pause_ic = NULL;
        h_sl_part = h_sl_aux = h_lb_part = h_lb_aux = NULL;
        h_led_badge = h_sfs_badge = h_sfs_btn = h_led_btn = h_zoff = NULL;
        for (int i = 0; i < 3; i++) { h_ex_name[i] = NULL; h_ex_val[i] = NULL; }
        h_thumb = h_thumb_ph = NULL;
        for (int i = 0; i < 3; i++) { h_heat_v[i] = NULL; h_heat_sub[i] = NULL; }
        break;
    case PG_MOVE:
        for (int i = 0; i < 3; i++) m_pos[i] = NULL;
        for (int i = 0; i < 5; i++) m_stepb[i] = NULL;
        for (int i = 0; i < 6; i++) m_amtb[i] = NULL;
        m_spd_lbl = m_zoff_lbl = NULL;
        break;
    case PG_TEMP:
        for (int i = 0; i < SENS_N; i++) {
            t_val[i] = NULL; t_sub[i] = NULL; t_ser[i] = NULL;
            t_leg_sw[i] = NULL; t_leg_tx[i] = NULL;
        }
        t_leg_n = 0;
        for (int i = 0; i < 5; i++) t_card_k[i] = -1;
        t_rest_l = NULL;
        t_sl_part = t_sl_aux = t_lb_part = t_lb_aux = t_ch_cur = NULL;
        t_chart = t_tgt_ln = NULL;
        break;
    case PG_MACRO:
        mac_page_label=mac_prev=mac_next=NULL;
        memset(macro_cells,0,sizeof(macro_cells));
        mac_list = mac_cnt = mac_prog = mac_edit_lbl = mac_hint = NULL;
        mac_ta = mac_kb = NULL;
        for (int i = 0; i < 3; i++) { mac_tab[i] = NULL; mac_tab_lbl[i] = NULL; }
        break;
    case PG_FILES: fil_page_label=fil_prev=fil_next=NULL; memset(file_cells,0,sizeof(file_cells)); fil_list = fil_prog = fil_ta = fil_kb = NULL; break;
    case PG_CON:   con_log = con_ta = con_kb = con_send_b = NULL; break;
    case PG_SET:
        s_br_sl = s_br_lb = s_dd_off = s_dd_slp = s_dd_th = NULL;
        s_tg_sav = s_tg_lock = s_tg_invz = s_wifi_b = NULL;
        s_conn_b[0] = s_conn_b[1] = NULL;
        break;
    case PG_EXCL:
        exl_list = exl_cnt = exl_plate = exl_hdr = exl_bed_lbl = NULL;
        break;
    case PG_WIFI:
        wf_list = wf_ssid_ta = wf_pass_ta = wf_ip_ta = wf_port_ta = NULL;
        wf_api_ta = wf_test_lbl = wf_stat_lbl = wf_scan_lbl = wf_kb = NULL;
        break;
    case PG_DIAG:
        for (int i = 0; i < 6; i++) es_lbl[i] = NULL;
        es_when_lbl = NULL;
        break;
    case PG_QUEUE:
        q_list = q_sum_lbl = q_state_lbl = q_cur_box = NULL;
        q_cur_name = q_cur_hint = q_cur_bar = q_cur_pct = q_pause_lbl = NULL;
        break;
    case PG_PREPRINT:
        pp_sw = pp_spool_lbl = pp_left_lbl = pp_spool_bar = NULL;
        pp_enough = pp_mod_lbl = NULL;
        break;
    case PG_HEALTH:
        for (int i = 0; i < 5; i++) { hz_lbl_pi[i] = NULL; hz_lbl_kl[i] = NULL; }
        for (int i = 0; i < 6; i++) hz_lbl_ln[i] = NULL;
        hz_lbl_host = hz_lbl_ip = NULL;
        break;
    case PG_SPOOL:
        spm_list = NULL;
        s_chip = s_name = s_vend = s_gram = s_bar = NULL;
        s_pct_l = s_need_l = s_badge = s_badge_l = s_count = NULL;
        break;
    case PG_HUB:
        hb_st = hb_fx = hb_rgb = hb_br = hb_swatch = hb_dot = NULL;
        hb_state_lbl = hb_sl = hb_sl_lbl = hb_case_tg = hb_case_lbl = NULL;
        for (int i = 0; i < 3; i++) hb_node_lbl[i] = NULL;
        break;
    }
}
static void page_destroy(int idx) {
    if (idx < 0 || idx >= PG_N) return;
    if (idx == PG_CON && con_kb) lv_obj_del(con_kb);   /* layer_top'ta yasiyor */
    if (idx == PG_WIFI && wf_kb) lv_obj_del(wf_kb);    /* layer_top'ta yasiyor */
    if (pages[idx]) lv_obj_del(pages[idx]);
    pages[idx] = NULL;
    nullify_page(idx);
}
static void (*const PAGE_BUILDERS[PG_N])(void) = {
    build_home, build_move, build_temp, build_macros,
    build_files, build_console, build_settings, build_exclude, build_wifi,
    build_diag, build_preprint, build_queue, build_health, build_spool,
    build_hub
};
static void show_page(int idx) {
    uint32_t page_started = lv_tick_get();
    if (idx < 0 || idx >= PG_N) idx = PG_HOME;
    dd_modal_close();          /* acik dropdown modali sayfa degisince kapansin */
    if (idx != cur_page) {
        // Keep the frequently visited control pages ready; lists remain bounded.
        bool cache = cur_page==PG_HOME || cur_page==PG_MOVE || cur_page==PG_TEMP || cur_page==PG_SET;
        if (cache && pages[cur_page]) lv_obj_add_flag(pages[cur_page],LV_OBJ_FLAG_HIDDEN);
        else page_destroy(cur_page);
    }
    cur_page = idx;
    bool newly_built = !pages[idx];
    if (newly_built) PAGE_BUILDERS[idx]();
    lv_obj_clear_flag(pages[idx], LV_OBJ_FLAG_HIDDEN);
    apply_nav_colors();
    if (idx == PG_MACRO) { mac_retry = 0; req_macros(); if (!newly_built) macros_render(); }
    if (idx == PG_FILES) { fil_retry = 0; req_files(); if (!newly_built) files_render(); }
    if (idx == PG_EXCL)  { req_objs(); objs_render(); }
    if (idx == PG_QUEUE) { deck_request("queue"); queue_render(); }
    if (idx == PG_HEALTH){ deck_request("sys");   health_render(); }
    if (idx == PG_DIAG)  { deck_request("es"); diag_render(); }
    if (idx == PG_SPOOL) {
        if (M.nspool <= 0) M.spool_loading = true;
        /* Spoolman integration is not enabled in this build. */
        spool_refresh();
    }
    lv_obj_invalidate(content);
    printf("[page] %lu page=%d build=%lu ms\n", (unsigned long)lv_tick_get(),idx,(unsigned long)(lv_tick_get()-page_started));
}
static void cb_nav(lv_event_t *e) {
    show_page((int)(intptr_t)lv_event_get_user_data(e));
}
static void cb_goto(lv_event_t *e) {
    show_page((int)(intptr_t)lv_event_get_user_data(e));
}
static void cb_goto_excl(lv_event_t *e) { (void)e; show_page(PG_EXCL); }
static void cb_goto_spool(lv_event_t *e){ (void)e; show_page(PG_SPOOL); }
static void cb_goto_temp(lv_event_t *e) { (void)e; show_page(PG_TEMP); }
static void cb_back_home(lv_event_t *e) { (void)e; show_page(PG_HOME); }

/* ============================ TOPBAR + NAV ============================ */
/* demo: .top 800x46, logo 26px, ad 14/700, durum 12px, sinyal + 96x30 STOP */
static void build_topbar(void) {
    lv_obj_t *tb = lv_obj_create(scr);
    lv_obj_set_size(tb, 800, 46);
    lv_obj_set_pos(tb, 0, 0);
    deck_style_bg_color(tb, C(bar), 0);
    lv_obj_set_style_bg_opa(tb, LV_OPA_COVER, 0);
    deck_style_border_color(tb, C(line), 0);
    lv_obj_set_style_border_side(tb, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_width(tb, 1, 0);
    lv_obj_set_style_radius(tb, 0, 0);
    lv_obj_set_style_pad_all(tb, 0, 0);
    lv_obj_clear_flag(tb, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *logo = lv_obj_create(tb);
    lv_obj_set_size(logo, 26, 26);
    lv_obj_set_pos(logo, 12, 9);
    deck_style_bg_color(logo, C(accent), 0);
    lv_obj_set_style_bg_opa(logo, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(logo, 0, 0);
    lv_obj_set_style_radius(logo, 13, 0);
    lv_obj_set_style_pad_all(logo, 0, 0);
    lv_obj_clear_flag(logo, LV_OBJ_FLAG_SCROLLABLE);
    tb_logo_lbl = mk_label(logo, &lv_font_montserrat_14,
                           lv_color_hex(0xffffff), "P");
    lv_obj_center(tb_logo_lbl);
    if (M.pname[0]) {
        char lb[2] = { M.pname[0], 0 };
        if (lb[0] >= 'a' && lb[0] <= 'z') lb[0] -= 32;
        lbl_set(tb_logo_lbl, lb);
    }

    tb_name = mk_label(tb, &lv_font_montserrat_14, C(ink), M.pname);
    lv_obj_set_pos(tb_name, 48, 14);

    tb_state = mk_label(tb, &lv_font_montserrat_12, C(muted), "connecting...");
    lv_obj_align_to(tb_state, tb_name, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    lv_obj_set_ext_click_area(tb_state, 10);
    lv_obj_add_event_cb(tb_state, cb_goto, LV_EVENT_CLICKED, (void *)(intptr_t)PG_WIFI);

    /* sinyal cubuklari — demo: 3 px genis, [6,9,12,15], tiklayinca health */
    lv_obj_t *sig = lv_obj_create(tb);
    lv_obj_set_size(sig, 30, 30);
    lv_obj_set_pos(sig, 656, 8);
    lv_obj_set_style_bg_opa(sig, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(sig, 0, 0);
    lv_obj_set_style_pad_all(sig, 0, 0);
    lv_obj_clear_flag(sig, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(sig, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(sig, cb_goto, LV_EVENT_CLICKED,
                        (void *)(intptr_t)PG_HEALTH);
    static const int bh[4] = { 6, 9, 12, 15 };
    for (int i = 0; i < 4; i++) {
        tb_sig[i] = lv_obj_create(sig);
        lv_obj_set_size(tb_sig[i], 3, bh[i]);
        lv_obj_set_pos(tb_sig[i], 4 + i * 5, 7 + (15 - bh[i]));
        deck_style_bg_color(tb_sig[i], C(chip), 0);
        lv_obj_set_style_bg_opa(tb_sig[i], LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(tb_sig[i], 0, 0);
        lv_obj_set_style_radius(tb_sig[i], 1, 0);
        lv_obj_set_style_pad_all(tb_sig[i], 0, 0);
        lv_obj_clear_flag(tb_sig[i], LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(tb_sig[i], LV_OBJ_FLAG_CLICKABLE);
    }

    /* 96x30 accent E-STOP */
    lv_obj_t *es = lv_button_create(tb);
    lv_obj_set_size(es, 96, 30);
    lv_obj_set_pos(es, 692, 8);
    deck_style_bg_color(es, C(accent), 0);
    lv_obj_set_style_bg_opa(es, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(es, 0, 0);
    lv_obj_set_style_radius(es, 9, 0);
    lv_obj_set_style_shadow_width(es, 0, 0);
    lv_obj_set_style_pad_all(es, 0, 0);
    lv_obj_add_event_cb(es, cb_estop, LV_EVENT_CLICKED, NULL);
    lv_obj_t *el = mk_label(es, &lv_font_montserrat_12,
                            lv_color_hex(0xffffff),
                            LV_SYMBOL_WARNING " E-STOP");
    lv_obj_center(el);
    tb_es_btn = es; tb_es_lbl = el;
    estop_apply();
}

/* demo: .nav 800x48 @y432, 7 hucre, ikon 16 / yazi 12, r9, margin 3 */
static void build_nav(void) {
    lv_obj_t *nv = lv_obj_create(scr);
    lv_obj_set_size(nv, 800, 48);
    lv_obj_set_pos(nv, 0, 432);
    deck_style_bg_color(nv, C(bar), 0);
    lv_obj_set_style_bg_opa(nv, LV_OPA_COVER, 0);
    deck_style_border_color(nv, C(line), 0);
    lv_obj_set_style_border_side(nv, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(nv, 1, 0);
    lv_obj_set_style_radius(nv, 0, 0);
    lv_obj_set_style_pad_all(nv, 0, 0);
    lv_obj_clear_flag(nv, LV_OBJ_FLAG_SCROLLABLE);

    static const char *icons[7] = {
        LV_SYMBOL_HOME, LV_SYMBOL_SHUFFLE, LV_SYMBOL_TINT, LV_SYMBOL_LIST,
        LV_SYMBOL_DIRECTORY, LV_SYMBOL_KEYBOARD, LV_SYMBOL_SETTINGS
    };
    static const char *names[7] = {
        "Home", "Move", "Temp", "Macros", "Files", "Console", "Settings"
    };
    for (int i = 0; i < 7; i++) {
        int x0 = (i * 800) / 7, x1 = ((i + 1) * 800) / 7;
        lv_obj_t *b = lv_button_create(nv);
        lv_obj_add_style(b, &ST_NAVB, 0);
        lv_obj_set_size(b, x1 - x0 - 6, 42);
        lv_obj_set_pos(b, x0 + 3, 3);
        lv_obj_add_event_cb(b, cb_nav, LV_EVENT_PRESSED, (void *)(intptr_t)i);
        navico[i] = mk_label(b, &lv_font_montserrat_14, C(muted), icons[i]);
        navlbl[i] = mk_label(b, &lv_font_montserrat_12, C(muted), names[i]);
        navbtn[i] = b;
    }
}

/* ============================ SAYFA GOVDESI ============================ */
/* demo koordinatlari mutlak: sayfa dolgusu 0 */
static lv_obj_t *mk_page(void) {
    lv_obj_t *p = lv_obj_create(content);
    lv_obj_set_size(p, 800, 386);
    lv_obj_set_pos(p, 0, 0);
    lv_obj_set_style_bg_opa(p, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_set_style_radius(p, 0, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    return p;
}

/* meta satirindaki "mini istatistik" etiketi */
static lv_obj_t *mk_meta(lv_obj_t *par, const char *txt) {
    return mk_label(par, &lv_font_montserrat_12, C(muted), txt);
}
/* ============================ SAYFA: HOME ============================
 * demo PAGES.home — kart(12,12,776,148) + 4 tile(y168) + fan(12,266) +
 * hizli butonlar(490,266)                                              */
static void home_led_apply(void) {
    if (!h_led_btn) return;
    bool on = M.led_on;
    deck_style_bg_color(h_led_btn, on ? C(sel) : C(card2), 0);
    deck_style_border_color(h_led_btn, on ? C(accent) : C(line), 0);
}

/* ikon + yazi iceren 86x84 hizli buton govdesi */
static lv_obj_t *home_quick(lv_obj_t *par, int x, const char *txt,
                            lv_event_cb_t cb) {
    lv_obj_t *b = mk_btn(par, x, 12, 86, 84, NULL, BK_DEF, NULL, cb, NULL);
    lv_obj_t *l = mk_label(b, &lv_font_montserrat_12, C(ink), txt);
    lv_obj_set_pos(l, 0, 54);
    lv_obj_set_width(l, 86);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    return b;
}

/* home 4. kutucugu (603,168): kart sirasinda nozzle/bed/chamber'dan SONRA
 * gelen 3 sensoru (XY Drivers / Power Bay / Chamber 2 ...) yazar. */
static void home_extra_refresh(void) {
    if (!h_ex_val[0]) return;
    int ebb = -1;
    for (int i=0;i<M.nxtra;++i)
        if (strstr(M.xtra_nm[i], "EBB")) { ebb=UI_HEAT_N+i; break; }
    char v[24];
    if (ebb>=0) sens_str(v,sizeof(v),ebb); else strlcpy(v,"--",sizeof(v));
    lbl_set(h_ex_val[0],v);
    sens_str(v,sizeof(v),UI_HEAT_POWERBAY);
    lbl_set(h_ex_val[1],v);
}
static void home_layout(bool active) {
    if (!h_hero || h_layout_active == (int)active) return;
    h_layout_active=active;
    if(active) {lv_obj_remove_flag(h_hero,LV_OBJ_FLAG_HIDDEN);lv_obj_add_flag(h_idle,LV_OBJ_FLAG_HIDDEN);}
    else {lv_obj_add_flag(h_hero,LV_OBJ_FLAG_HIDDEN);lv_obj_remove_flag(h_idle,LV_OBJ_FLAG_HIDDEN);}
    for(int i=0;i<5;++i) {
        lv_obj_set_y(h_tiles[i],active?168:56);
        lv_obj_set_height(h_tiles[i],active?90:202);
        lv_obj_t *value=i<3?h_heat_v[i]:h_ex_val[i-3];
        lv_obj_set_y(value,active?37:74);
        lv_obj_set_style_text_font(value,active?&lv_font_montserrat_28:&lv_font_montserrat_48,0);
        if(i<3) {
            lv_obj_set_pos(h_heat_sub[i],12,active?68:142);
        }
    }
}

static void build_home(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_HOME] = pg;

    /* ---------------- ust kart ---------------- */
    lv_obj_t *hero = h_hero = mk_box(pg, 12, 12, 776, 148, false);
    h_layout_active=-1;

    /* gcode thumbnail 124x124 */
    lv_obj_t *pv = mk_box(hero, 12, 12, 124, 124, true);
    h_thumb_ph = mk_label(pv, &lv_font_montserrat_12, C(dim), "no preview");
    lv_obj_center(h_thumb_ph);
    h_thumb = lv_image_create(pv);
    lv_obj_set_size(h_thumb, TH_W, TH_H);
    lv_obj_center(h_thumb);
    lv_obj_add_flag(h_thumb, LV_OBJ_FLAG_HIDDEN);
    if (thumb_valid) thumb_attach();

    /* dosya adi */
    h_file = mk_label(hero, &lv_font_montserrat_16, C(ink), "No print");
    lv_label_set_long_mode(h_file, LV_LABEL_LONG_DOT);
    lv_obj_set_width(h_file, 384);
    lv_obj_set_pos(h_file, 150, 14);

    /* yuzde + katman + ETA */
    h_pct = mk_label(hero, &lv_font_montserrat_28, C(accent), "0");
    lv_obj_set_pos(h_pct, 150, 44);
    h_pct_sym = mk_label(hero, &lv_font_montserrat_12, C(muted), "%");
    lv_obj_set_pos(h_pct_sym, 204, 64);
    /* Layer solda, ETA sagda — demo ile ayni satir */
    h_meta_layer = mk_meta(hero, "Layer 0 / 0");
    lv_obj_set_pos(h_meta_layer, 222, 64);
    h_meta_left = TR(hero, 150, 64, 384, &lv_font_montserrat_12, C(muted), "");
    /* demo'da ayri gosterilmeyen degerler; setter'lar icin gizli tutulur */
    h_meta_fil = NULL;

    /* ---- Speed / Flow cipleri: katman satirinin hemen yaninda ---- */
    /* 120x24 -> 188x34: these open the speed popup / flow numpad and were
     * the smallest touch targets on the page */
    lv_obj_t *spc = mk_box(hero, 150, 80, 188, 34, true);
    lv_obj_set_ext_click_area(spc, 4);
    T(spc, 12, 9, &lv_font_montserrat_14, C(muted), "Speed");
    h_meta_speed = TR(spc, 12, 8, 162, &lv_font_montserrat_14, C(ink), "100%");
    lv_obj_add_flag(spc, LV_OBJ_FLAG_CLICKABLE);
    tap_fx(spc);
    lv_obj_add_event_cb(spc, sp_open_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *flc = mk_box(hero, 346, 80, 188, 34, true);
    lv_obj_set_ext_click_area(flc, 4);
    T(flc, 12, 9, &lv_font_montserrat_14, C(muted), "Flow");
    h_meta_flow = TR(flc, 12, 8, 162, &lv_font_montserrat_14, C(ink), "100%");
    lv_obj_add_flag(flc, LV_OBJ_FLAG_CLICKABLE);
    tap_fx(flc);
    lv_obj_add_event_cb(flc, cb_np_flow, LV_EVENT_CLICKED, NULL);

    h_bar = mk_pbar(hero, 150, 124, 384, 8, C(accent));

    /* pause / stop / exclude + spoolman */
    h_pause = mk_btn(hero, 548, 17, 103, 52, NULL, BK_DAN,
                     &lv_font_montserrat_14, cb_pause, NULL);
    h_pause_ic = mk_label(h_pause, &lv_font_montserrat_14, C(accent),
                          LV_SYMBOL_PAUSE " PAUSE");
    lv_obj_center(h_pause_ic);
    mk_btn(hero, 661, 17, 103, 52, LV_SYMBOL_STOP " STOP", BK_DEF,
           &lv_font_montserrat_14, cb_stop, NULL);
    h_idle=mk_box(pg,12,12,776,36,false);
    T(h_idle,12,10,&lv_font_montserrat_12,C(muted),"NO ACTIVE PRINT");
    T(h_idle,560,10,&lv_font_montserrat_12,C(dim),"LIVE TEMPERATURES");
    static const char *tnames[5]={"NOZZLE","BED","CHAMBER","EBB","POWER"};
    static lv_event_cb_t tcbs[5]={cb_np_nozzle,cb_np_bed,cb_np_chamber,cb_goto_temp,cb_goto_temp};
    for(int i=0;i<5;++i) {
        lv_obj_t *t=h_tiles[i]=mk_box(pg,12+i*157,168,148,90,false);
        lv_obj_add_flag(t,LV_OBJ_FLAG_CLICKABLE);tap_fx(t);
        lv_obj_add_event_cb(t,tcbs[i],LV_EVENT_CLICKED,NULL);
        Tk(t,12,14,tnames[i]);
        lv_obj_t *v=mk_label(t,&lv_font_montserrat_28,i<3?heat_col(i):C(good),"--");
        lv_obj_set_pos(v,12,37);
        if(i<3) {
            h_heat_v[i]=v;
            h_heat_sub[i]=T(t,12,68,&lv_font_montserrat_12,C(muted),"/ off");
        } else { h_ex_val[i-3]=v; }
    }
    home_extra_refresh();
    home_layout(M.printing || M.paused);

    /* ---------------- fanlar ---------------- */
    lv_obj_t *fc = mk_box(pg, 12, 266, 300, 108, false);
    Tk(fc, 12, 11, "PART FAN");
    h_lb_part = TR(fc, 12, 10, 274, &lv_font_montserrat_14, C(fan), "0%");
    h_sl_part = mk_slim(fc, 12, 33, 274, false, cb_fan_part, NULL);
    Tk(fc, 12, 60, "AUX FAN");
    h_lb_aux = TR(fc, 12, 59, 274, &lv_font_montserrat_14, C(fan), "0%");
    h_sl_aux = mk_slim(fc, 12, 82, 274, false, cb_fan_aux, NULL);

    lv_obj_t *of=mk_box(pg,320,266,162,108,false);
    Tk(of,12,11,"OTHER FANS");
    for(int i=0;i<2;++i){
        h_other_names[i]=mk_label(of,&lv_font_montserrat_12,C(muted),M.fan_names[i+2][0]?M.fan_names[i+2]:"--");
        lv_obj_set_pos(h_other_names[i],12,43+i*33);lv_obj_set_width(h_other_names[i],88);
        lv_label_set_long_mode(h_other_names[i],LV_LABEL_LONG_DOT);
    }
    for(int i=0;i<2;++i) {
        h_other_fans[i]=TR(of,104,41+i*33,46,&lv_font_montserrat_14,C(fan),"--");
        lbl_fmt(h_other_fans[i],"%d%%",M.fan[UI_FAN_PB+i]);
    }

    /* ---------------- hizli butonlar ---------------- */
    lv_obj_t *qb = mk_box(pg, 490, 266, 298, 108, false);

    h_led_btn = home_quick(qb, 12, "LIGHT", cb_led);
    lv_obj_t *li = mk_label(h_led_btn, &lv_font_montserrat_16, C(accent),
                            LV_SYMBOL_CHARGE);
    lv_obj_set_pos(li, 0, 24);
    lv_obj_set_width(li, 86);
    lv_obj_set_style_text_align(li, LV_TEXT_ALIGN_CENTER, 0);
    home_led_apply();

    /* was SFS (sensor retired). Live Z offset readout; opens babystep. */
    lv_obj_t *zq = home_quick(qb, 106, "Z OFFSET", bs_open_cb);
    h_zoff = mk_label(zq, &lv_font_montserrat_16, C(accent), "+0.000");
    lv_obj_set_pos(h_zoff, 0, 24);
    lv_obj_set_width(h_zoff, 86);
    lv_obj_set_style_text_align(h_zoff, LV_TEXT_ALIGN_CENTER, 0);
    lbl_fmt(h_zoff, "%+.3f", (double)M.zoff_um / 1000.0);

    lv_obj_t *cb2 = home_quick(qb, 200, "COOLDOWN", cb_cooldown);
    mk_snowflake(cb2, 34, 26, C(cha));

    /* ---------------- modeldeki degerleri bas ---------------- */
    lbl_set(h_file, M.fname[0] ? M.fname : "No print");
    lbl_fmt(h_pct, "%d", M.prog);
    lv_bar_set_value(h_bar, M.prog, LV_ANIM_OFF);
    lbl_fmt(h_meta_layer, "Layer %d / %d", M.layer_c, M.layer_m);
    lbl_set(h_meta_left, M.tleft);
    lbl_fmt(h_meta_speed, "%d%%", M.speed);
    lbl_fmt(h_meta_flow, "%d%%", M.flow);
    for (int i = 0; i < 3; i++) {
        if (!M.heat_seen[i]) continue;
        char hb[20], sb3[20];
        snprintf(hb, sizeof(hb), "%d\xC2\xB0", M.heat_cur[i]);
        if (M.heat_has[i] && M.heat_tgt[i] > 0)
            snprintf(sb3, sizeof(sb3), "/ %d", M.heat_tgt[i]);
        else
            snprintf(sb3, sizeof(sb3), "/ off");
        lbl_set(h_heat_v[i], hb);
        lbl_set(h_heat_sub[i], sb3);

    }
    lv_slider_set_value(h_sl_part, M.fan[UI_FAN_PART], LV_ANIM_OFF);
    lv_slider_set_value(h_sl_aux, M.fan[UI_FAN_AUX], LV_ANIM_OFF);
    lbl_fmt(h_lb_part, "%d%%", M.fan[UI_FAN_PART]);
    lbl_fmt(h_lb_aux, "%d%%", M.fan[UI_FAN_AUX]);
    if (M.paused) {
        lbl_set(h_pause_ic, LV_SYMBOL_PLAY " RESUME");
    }
}

/* ============================ SAYFA: MOVE ============================ */
/* Submit each motion as one Moonraker request and preserve positioning modes. */
static void jog(float dx, float dy, float dz) {
    char move[64], g[192];
    if (dz != 0) snprintf(move, sizeof(move), "G1 Z%.1f F600", (double)dz);
    else snprintf(move, sizeof(move), "G1 X%.1f Y%.1f F6000", (double)dx, (double)dy);
    snprintf(g, sizeof(g), "SAVE_GCODE_STATE NAME=deck_jog\nG91\n%s\nRESTORE_GCODE_STATE NAME=deck_jog", move);
    deck_gcode(g);
}
static void cb_jog(lv_event_t *e) {
    int d = (int)(intptr_t)lv_event_get_user_data(e);
    float s = M.move_step;
    switch (d) {
    case 0: jog(0,  s, 0); break;   /* Y+ */
    case 1: jog(0, -s, 0); break;   /* Y- */
    case 2: jog(-s, 0, 0); break;   /* X- */
    case 3: jog( s, 0, 0); break;   /* X+ */
    /* Invert Z (bed moves): the UP arrow lifts the bed, i.e. Z-, exactly
     * like Voyager's Toolhead card. Off: the up arrow raises the nozzle. */
    case 4: jog(0, 0, M.invz ? -s :  s); break;   /* up arrow   */
    case 5: jog(0, 0, M.invz ?  s : -s); break;   /* down arrow */
    }
}
static void step_apply(void) {
    for (int i = 0; i < 5; i++) {
        bool on = (STEPS[i] == M.move_step);
        deck_style_bg_color(m_stepb[i], on ? C(sel) : C(card2), 0);
        deck_style_border_color(m_stepb[i], on ? C(accent) : C(line), 0);
    }
}
static void amt_apply(void) {
    for (int i = 0; i < 6; i++) {
        bool on = (AMOUNTS[i] == M.ext_amount);
        deck_style_bg_color(m_amtb[i], on ? C(sel) : C(card2), 0);
        deck_style_border_color(m_amtb[i], on ? C(accent) : C(line), 0);
    }
}
static void cb_step(lv_event_t *e) {
    M.move_step = STEPS[(int)(intptr_t)lv_event_get_user_data(e)];
    step_apply();
}
static void cb_amt(lv_event_t *e) {
    int i=(int)(intptr_t)lv_event_get_user_data(e);
    if(i<0 || i>=6) return;
    M.ext_amount = AMOUNTS[i];
    amt_apply();
}
static void act_extrude(void) {
    char g[192];
    snprintf(g, sizeof(g), "SAVE_GCODE_STATE NAME=deck_ext\nM83\nG1 E%d F%d\nRESTORE_GCODE_STATE NAME=deck_ext", M.ext_amount, M.ext_speed * 60);
    deck_gcode(g);
    char m[28]; snprintf(m, sizeof(m), "Extrude %d mm", M.ext_amount);
    ui_toast(m);
}
static void act_retract(void) {
    char g[192];
    snprintf(g, sizeof(g), "SAVE_GCODE_STATE NAME=deck_ext\nM83\nG1 E-%d F%d\nRESTORE_GCODE_STATE NAME=deck_ext", M.ext_amount, M.ext_speed * 60);
    deck_gcode(g);
    char m[28]; snprintf(m, sizeof(m), "Retract %d mm", M.ext_amount);
    ui_toast(m);
}
static void cb_extrude(lv_event_t *e) { (void)e; show_confirm("Extrude filament? Are you sure?", act_extrude); }
static void cb_retract(lv_event_t *e) { (void)e; show_confirm("Retract filament? Are you sure?", act_retract); }
static void cb_fil_stub(lv_event_t *e) {
    (void)e;
    ui_toast("Not configured yet");
}

/* Save = Z_OFFSET_APPLY_PROBE only, like Voyager's Live Z card and the web
 * UI. It used to chain SAVE_CONFIG and therefore refused to run during a
 * print -- exactly when babystepping happens (first layer), so Save looked
 * dead. APPLY_PROBE is fine mid-print: it folds the live offset into the
 * probe's z_offset as a pending config change, no restart. SAVE_CONFIG is
 * left to the user, after the print. */
static void cb_zsave(lv_event_t *e) {
    (void)e;
    if (!M.zoff_um) { ui_toast("Z offset is 0.000 - nothing to save"); return; }
    deck_gcode("Z_OFFSET_APPLY_PROBE");
    ui_toast("Z_OFFSET_APPLY_PROBE sent - SAVE_CONFIG later to keep it");
}

/* ============================ Z BABYSTEP MODAL ============================
 * Full-screen panel on lv_layer_top. Replaces the 54x28 px inline buttons on
 * the Move page (about 7x4 mm on the 5" panel -- too small to hit reliably).
 * Opened from Home (Z OFFSET quick button), Move (Z offset bar) and
 * Settings (Z Offset). Layout follows Voyager UI's Live Z card: closer /
 * value / farther, step segment, Clear + Save.
 *
 * The readout is Klipper's own value (gcode_move.homing_origin[2], hub key
 * 'zoffset'), so it shows what the printer actually applied, not a local
 * guess. A tap therefore takes one publish cycle (~250 ms) to show up. */
static lv_obj_t *ov_bs = NULL, *bs_val = NULL, *bs_z = NULL;
static lv_obj_t *bs_stepb[5];
static lv_obj_t *bs_dir_t[2], *bs_dir_st[2];   /* [0] down arrow, [1] up arrow */
static const float BS_STEPS[5]   = { 0.005f, 0.01f, 0.025f, 0.05f, 0.1f };
static const char *BS_STEP_T[5]  = { "0.005", "0.01", "0.025", "0.05", "0.1" };
static int bs_step = 1;                        /* 0.01 like Voyager */

static void bs_render(void) {
    if (!ov_bs || lv_obj_has_flag(ov_bs, LV_OBJ_FLAG_HIDDEN)) return;
    lbl_fmt(bs_val, "%+.3f", (double)M.zoff_um / 1000.0);
    deck_style_text_color(bs_val, M.zoff_um ? C(accent) : C(ink), 0);
    lbl_fmt(bs_z, "Z  %.2f mm", (double)M.pz);
    /* Voyager Live Z: with a moving bed (Invert Z) the up arrow lifts the
     * bed, which brings it CLOSER; with a moving nozzle it is FARTHER. */
    static const char *T_[2][2]  = { { "CLOSER", "FARTHER" },     /* nozzle moves */
                                     { "FARTHER", "CLOSER" } };   /* bed moves    */
    static const char *ST_[2][2] = { { "nozzle down", "nozzle up" },
                                     { "bed down", "bed up" } };
    int iv = M.invz ? 1 : 0;
    for (int i = 0; i < 2; i++) {
        if (bs_dir_t[i])  lbl_set(bs_dir_t[i],  T_[iv][i]);
        if (bs_dir_st[i]) lbl_set(bs_dir_st[i], ST_[iv][i]);
    }
    for (int i = 0; i < 5; i++) {
        if (!bs_stepb[i]) continue;
        bool on = (i == bs_step);
        deck_style_bg_color(bs_stepb[i], on ? C(sel) : C(card2), 0);
        deck_style_border_color(bs_stepb[i], on ? C(accent) : C(line), 0);
        lv_obj_t *l = lv_obj_get_child(bs_stepb[i], 0);
        if (l) deck_style_text_color(l, on ? C(accent) : C(ink), 0);
    }
}
static void bs_open_cb(lv_event_t *e) {
    (void)e;
    if (!ov_bs) return;
    lv_obj_clear_flag(ov_bs, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_bs);
    bs_render();
}
static void bs_close_cb(lv_event_t *e) {
    (void)e;
    if (ov_bs) lv_obj_add_flag(ov_bs, LV_OBJ_FLAG_HIDDEN);
}
static void bs_step_cb(lv_event_t *e) {
    bs_step = (int)(intptr_t)lv_event_get_user_data(e);
    bs_render();
}
/* user data = which arrow (0 down, 1 up). Offset sign: closer = negative.
 * nozzle moves: down arrow = closer;  bed moves: down arrow = farther. */
static void bs_adj_cb(lv_event_t *e) {
    int arrow = (int)(intptr_t)lv_event_get_user_data(e);
    int dir = (arrow == 0) ? (M.invz ? +1 : -1) : (M.invz ? -1 : +1);
    char g[56];
    snprintf(g, sizeof(g), "SET_GCODE_OFFSET Z_ADJUST=%.3f MOVE=1",
             (double)(dir * BS_STEPS[bs_step]));
    deck_gcode(g);
}
static void act_zclear(void) { deck_gcode("SET_GCODE_OFFSET Z=0 MOVE=1"); }
static void bs_clear_cb(lv_event_t *e) {
    (void)e;
    if (!M.zoff_um) return;
    show_confirm("Clear Z offset to 0.000?", act_zclear);
}

/* one of the two big arrow buttons: 0 = down arrow (left), 1 = up (right).
 * The words under the arrow are filled in by bs_render() from Invert Z. */
static void bs_dir_btn(lv_obj_t *par, int x, int arrow) {
    lv_obj_t *b = mk_btn(par, x, 84, 240, 172, NULL, BK_DEF, NULL,
                         bs_adj_cb, (void *)(intptr_t)arrow);
    lv_obj_t *ic = mk_label(b, &lv_font_montserrat_48, C(accent),
                            arrow == 0 ? LV_SYMBOL_DOWN : LV_SYMBOL_UP);
    lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 22);
    bs_dir_t[arrow] = mk_label(b, &lv_font_montserrat_22, C(ink), "");
    lv_obj_set_width(bs_dir_t[arrow], 240);
    lv_obj_set_style_text_align(bs_dir_t[arrow], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(bs_dir_t[arrow], 0, 96);
    bs_dir_st[arrow] = mk_label(b, &lv_font_montserrat_14, C(muted), "");
    lv_obj_set_width(bs_dir_st[arrow], 240);
    lv_obj_set_style_text_align(bs_dir_st[arrow], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(bs_dir_st[arrow], 0, 130);
}

static void build_babystep(void) {
    ov_bs = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_bs, 800, 480);
    lv_obj_set_pos(ov_bs, 0, 0);
    deck_style_bg_color(ov_bs, C(bg), 0);
    lv_obj_set_style_bg_opa(ov_bs, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(ov_bs, 0, 0);
    lv_obj_set_style_radius(ov_bs, 0, 0);
    lv_obj_set_style_pad_all(ov_bs, 0, 0);
    lv_obj_clear_flag(ov_bs, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_bs, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(ov_bs, LV_OBJ_FLAG_CLICKABLE);   /* nothing below reacts */

    T(ov_bs, 24, 22, &lv_font_montserrat_22, C(ink), "Z Offset");
    T(ov_bs, 24, 52, &lv_font_montserrat_12, C(muted),
      "live babystep  -  SET_GCODE_OFFSET Z_ADJUST, applied immediately");
    mk_btn(ov_bs, 660, 14, 116, 56, LV_SYMBOL_CLOSE "  Close", BK_DEF,
           &lv_font_montserrat_16, bs_close_cb, NULL);

    bs_dir_btn(ov_bs, 24, 0);
    bs_dir_btn(ov_bs, 536, 1);

    /* centre readout */
    lv_obj_t *vb = mk_box(ov_bs, 276, 84, 248, 172, true);
    lv_obj_clear_flag(vb, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *cap = mk_label(vb, &lv_font_montserrat_12, C(muted), "Z OFFSET");
    lv_obj_align(cap, LV_ALIGN_TOP_MID, 0, 16);
    bs_val = mk_label(vb, &lv_font_montserrat_48, C(ink), "+0.000");
    lv_obj_align(bs_val, LV_ALIGN_TOP_MID, 0, 46);
    lv_obj_t *mm = mk_label(vb, &lv_font_montserrat_16, C(muted), "mm");
    lv_obj_align(mm, LV_ALIGN_TOP_MID, 0, 104);
    bs_z = mk_label(vb, &lv_font_montserrat_12, C(dim), "");
    lv_obj_align(bs_z, LV_ALIGN_BOTTOM_MID, 0, -14);

    /* step segment: 5 x 144x60 */
    T(ov_bs, 24, 274, &lv_font_montserrat_12, C(muted), "STEP (mm)");
    for (int i = 0; i < 5; i++)
        bs_stepb[i] = mk_btn(ov_bs, 24 + i * 152, 294, 144, 60, BS_STEP_T[i],
                             BK_DEF, &lv_font_montserrat_20, bs_step_cb,
                             (void *)(intptr_t)i);

    /* bottom: Clear | hint | Save */
    mk_btn(ov_bs, 24, 376, 240, 64, "Clear", BK_DEF, &lv_font_montserrat_16,
           bs_clear_cb, NULL);
    lv_obj_t *h = mk_label(ov_bs, &lv_font_montserrat_12, C(dim),
                           "Save = Z_OFFSET_APPLY_PROBE\n"
                           "run SAVE_CONFIG after the print");
    lv_obj_set_width(h, 248);
    lv_obj_set_style_text_align(h, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(h, 276, 392);
    mk_btn(ov_bs, 536, 376, 240, 64, LV_SYMBOL_SAVE "  Save", BK_DEF,
           &lv_font_montserrat_16, cb_zsave, NULL);
}

/* ============================ SAYFA: MOVE ============================
 * demo PAGES.move — konum(12,12) + z-offset(306,12) + jog(12,68) +
 * Z sutunu(234,68) + 5 aksiyon(306,68) + STEP(306,144) + EXTRUDE(306,236)
 * + filament satiri(y324)                                              */
static void cb_goto_diag(lv_event_t *e) { (void)e; show_page(PG_DIAG); }

static void build_move(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_MOVE] = pg;
    /* Layout (content 800x386): position + Z-offset bar (y12,h56), jog pad
     * 252x230 + Z column 92x230 (y80), actions / STEP / EXTRUDE on the right,
     * filament row (y322,h56). Every target >= 40 px high, jog keys 76x68. */

    /* ---- position ---- */
    lv_obj_t *pb = mk_box(pg, 12, 12, 400, 56, false);
    static const char *ax[3] = { "X", "Y", "Z" };
    static const int   axx[3] = { 16, 146, 276 };
    for (int i = 0; i < 3; i++) {
        T(pb, axx[i], 19, &lv_font_montserrat_14, C(muted), ax[i]);
        m_pos[i] = mk_label(pb, &lv_font_montserrat_20, C(ink), "");
        lv_obj_set_pos(m_pos[i], axx[i] + 18, 16);
    }
    /* BUGFIX: pages are built lazily and ui_set_pos() drops unchanged
     * values, so on an idle printer the labels used to sit at 0.0 forever
     * after re-entering the page. Paint the model on build. */
    lbl_fmt(m_pos[0], "%.1f", (double)M.px);
    lbl_fmt(m_pos[1], "%.1f", (double)M.py);
    lbl_fmt(m_pos[2], "%.2f", (double)M.pz);

    /* ---- Z offset bar -> babystep modal ---- */
    lv_obj_t *zb = mk_btn(pg, 424, 12, 364, 56, NULL, BK_DEF, NULL,
                          bs_open_cb, NULL);
    lv_obj_t *zl = mk_label(zb, &lv_font_montserrat_12, C(muted), "Z OFFSET");
    lv_obj_align(zl, LV_ALIGN_LEFT_MID, 16, 0);
    m_zoff_lbl = mk_label(zb, &lv_font_montserrat_22, C(accent), "+0.000");
    lv_obj_align(m_zoff_lbl, LV_ALIGN_LEFT_MID, 100, 0);
    lv_obj_t *zr = mk_label(zb, &lv_font_montserrat_14, C(ink),
                            "Babystep  " LV_SYMBOL_RIGHT);
    lv_obj_align(zr, LV_ALIGN_RIGHT_MID, -16, 0);
    lbl_fmt(m_zoff_lbl, "%+.3f", (double)M.zoff_um / 1000.0);

    /* ---- jog pad: 3x3 grid of 76x68, 8 px gaps ---- */
    lv_obj_t *jb = mk_box(pg, 12, 80, 252, 230, false);
    mk_btn(jb, 88,   8, 76, 68, LV_SYMBOL_UP,    BK_DEF, &lv_font_montserrat_20,
           cb_jog, (void *)(intptr_t)0);
    mk_btn(jb, 88, 154, 76, 68, LV_SYMBOL_DOWN,  BK_DEF, &lv_font_montserrat_20,
           cb_jog, (void *)(intptr_t)1);
    mk_btn(jb,  8,  81, 76, 68, LV_SYMBOL_LEFT,  BK_DEF, &lv_font_montserrat_20,
           cb_jog, (void *)(intptr_t)2);
    mk_btn(jb, 168, 81, 76, 68, LV_SYMBOL_RIGHT, BK_DEF, &lv_font_montserrat_20,
           cb_jog, (void *)(intptr_t)3);
    /* Center intentionally empty: homing is only available via confirmation. */

    /* ---- Z column ---- */
    lv_obj_t *zc = mk_box(pg, 276, 80, 92, 230, false);
    lv_obj_t *zu = mk_btn(zc, 8,   8, 76, 103,
                          M.invz ? LV_SYMBOL_UP "\nBed\nup" : LV_SYMBOL_UP "\nZ+",
                          BK_DEF, &lv_font_montserrat_16, cb_jog,
                          (void *)(intptr_t)4);
    lv_obj_t *zd = mk_btn(zc, 8, 119, 76, 103,
                          M.invz ? "Bed\ndown\n" LV_SYMBOL_DOWN : "Z-\n" LV_SYMBOL_DOWN,
                          BK_DEF, &lv_font_montserrat_16, cb_jog,
                          (void *)(intptr_t)5);
    lv_obj_set_style_text_align(lv_obj_get_child(zu, 0), LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_align(lv_obj_get_child(zd, 0), LV_TEXT_ALIGN_CENTER, 0);

    /* ---- 5 actions: 76x64 ---- */
    static const char *an[5] = { "Home All", "Motors Off", "Z-Tilt",
                                 "Origin", "Diag" };
    static const char *ai[5] = { LV_SYMBOL_HOME, LV_SYMBOL_POWER,
                                 LV_SYMBOL_SHUFFLE, LV_SYMBOL_GPS,
                                 LV_SYMBOL_SETTINGS };
    static lv_event_cb_t acb[5] = { cb_home, cb_moff, cb_ztilt, cb_origin,
                                    cb_goto_diag };
    for (int i = 0; i < 5; i++) {
        lv_obj_t *ab = mk_sq(pg, ai[i], an[i], i == 0 ? SQ_DANG : SQ_PLAIN,
                             acb[i], NULL);
        lv_obj_set_size(ab, 76, 64);
        lv_obj_set_pos(ab, 380 + i * 83, 80);
    }

    /* ---- STEP: 5 x 72x40 ---- */
    lv_obj_t *sb = mk_box(pg, 380, 152, 408, 74, false);
    Tk(sb, 12, 8, "JOG STEP (mm)");
    static const char *sn[5] = { "0.1", "1", "10", "50", "100" };
    for (int i = 0; i < 5; i++)
        m_stepb[i] = mk_btn(sb, 12 + i * 78, 26, 72, 40, sn[i], BK_DEF,
                            &lv_font_montserrat_16, cb_step,
                            (void *)(intptr_t)i);
    step_apply();

    /* ---- EXTRUDE AMOUNT ---- */
    lv_obj_t *eb = mk_box(pg, 380, 236, 408, 74, false);
    Tk(eb, 12, 8, "EXTRUDE AMOUNT (mm)");
    static const char *en[6] = { "1", "5", "10", "25", "50", "100" };
    for (int i = 0; i < 6; i++)
        m_amtb[i] = mk_btn(eb, 12 + i * 65, 26, 60, 40, en[i], BK_DEF,
                           &lv_font_montserrat_16, cb_amt,
                           (void *)(intptr_t)i);
    amt_apply();

    /* ---- filament row ---- */
    mk_btn(pg,  12, 322, 185, 56, LV_SYMBOL_DOWN " Filament Load",   BK_DEF,
           &lv_font_montserrat_14, cb_fil_stub, NULL);
    mk_btn(pg, 209, 322, 185, 56, LV_SYMBOL_UP " Filament Unload", BK_DEF,
           &lv_font_montserrat_14, cb_fil_stub, NULL);
    mk_btn(pg, 406, 322, 185, 56, LV_SYMBOL_DOWN " Extrude", BK_DEF,
           &lv_font_montserrat_14, cb_extrude, NULL);
    mk_btn(pg, 603, 322, 185, 56, LV_SYMBOL_UP " Retract", BK_DEF,
           &lv_font_montserrat_14, cb_retract, NULL);
    m_spd_lbl = NULL;
}

/* ============================ SAYFA: DIAG ============================
 * demo PAGES.diag — endstop / prob durumu                              */
/* Sorgulari hub tarafi calistirip sonucu 'es' satirlariyla geri veriyor
 * (ham gcode ciktisi yalnizca Console'a dusuyordu). */
static void cb_q_endstops(lv_event_t *e) {
    (void)e; deck_request("es"); ui_toast("Query endstops");
}
static void cb_q_probe(lv_event_t *e) {
    (void)e; deck_request("es"); ui_toast("Query probe");
}
static void cb_q_accuracy(lv_event_t *e) {
    (void)e; deck_gcode("PROBE_ACCURACY"); ui_toast("Probe accuracy...");
}

static void diag_render(void) {
    for (int i = 0; i < 6; i++) {
        if (!es_lbl[i]) continue;
        const char *v = M.es_v[i][0] ? M.es_v[i] : "--";
        lbl_set(es_lbl[i], v);
        lv_color_t c = C(ink);
        if (strstr(v, "TRIGGER") || strstr(v, "present")) c = C(good);
        deck_style_text_color(es_lbl[i], c, 0);
    }
    if (es_when_lbl)
        lbl_fmt(es_when_lbl, "last query %s",
                M.es_when[0] ? M.es_when : "--:--");
}

static void build_diag(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_DIAG] = pg;

    lv_obj_t *hb = mk_box(pg, 12, 12, 660, 44, false);
    T(hb, 12, 14, &lv_font_montserrat_14, C(ink), "Endstops & probe");
    es_when_lbl = TR(hb, 300, 16, 346, &lv_font_montserrat_12, C(dim),
                     "last query --:--");
    mk_btn(pg, 684, 12, 104, 44, LV_SYMBOL_CLOSE " Close", BK_DEF,
           &lv_font_montserrat_12, cb_goto, (void *)(intptr_t)PG_MOVE);

    static const char *cn[5] = { "X endstop", "Y endstop", "Z endstop",
                                 "Probe (eddy)", "Filament sensor" };
    static const int cx[5] = { 12, 274, 536, 12, 274 };
    static const int cy[5] = { 68, 68, 68, 170, 170 };
    static const int cw[5] = { 250, 250, 252, 250, 250 };
    for (int i = 0; i < 5; i++) {
        lv_obj_t *c = mk_box(pg, cx[i], cy[i], cw[i], 90, false);
        Tk(c, 12, 14, cn[i]);
        /* demo: deger kenarlikli bir "pill" icinde */
        lv_obj_t *chip = lv_obj_create(c);
        lv_obj_set_size(chip, LV_SIZE_CONTENT, 30);
        lv_obj_set_pos(chip, 12, 46);
        deck_style_bg_color(chip, C(card2), 0);
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
        deck_style_border_color(chip, C(line), 0);
        lv_obj_set_style_border_width(chip, 1, 0);
        lv_obj_set_style_radius(chip, 9, 0);
        lv_obj_set_style_pad_hor(chip, 12, 0);
        lv_obj_set_style_pad_ver(chip, 0, 0);
        lv_obj_clear_flag(chip, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(chip, LV_OBJ_FLAG_CLICKABLE);
        es_lbl[i] = mk_label(chip, &lv_font_montserrat_12, C(ink), "--");
        lv_obj_center(es_lbl[i]);
    }
    lv_obj_t *ac = mk_box(pg, 536, 170, 252, 90, false);
    Tk(ac, 12, 14, "Probe accuracy (10x)");
    es_lbl[5] = mk_label(ac, &lv_font_montserrat_20, C(good), "--");
    lv_obj_set_pos(es_lbl[5], 12, 48);
    Tdim(ac, 92, 56, "mm sigma / range");

    mk_btn(pg,  12, 272, 250, 54, LV_SYMBOL_REFRESH " QUERY ENDSTOPS", BK_DEF,
           &lv_font_montserrat_12, cb_q_endstops, NULL);
    mk_btn(pg, 274, 272, 250, 54, LV_SYMBOL_GPS " PROBE ACCURACY", BK_DEF,
           &lv_font_montserrat_12, cb_q_accuracy, NULL);
    mk_btn(pg, 536, 272, 252, 54, LV_SYMBOL_LIST " QUERY PROBE", BK_DEF,
           &lv_font_montserrat_12, cb_q_probe, NULL);

    Tdim(pg, 12, 340, "Values are read-only "
                      "- nothing is sent until you press a button.");
    diag_render();
}

/* ============================ SAYFA: TEMP ============================ */
/* ============================ SAYFA: TEMP ============================
 * demo PAGES.temp — 3 kart(12,12/136/260) + grafik(274,12) + fanlar(274,242)
 */
/* legend etiketlerini maskeye gore senkronla (gizli = uzeri cizili) */
static void legend_sync(void) {
    for (int i = 0; i < t_leg_n; i++) {
        if (!t_leg_tx[i]) continue;
        int k = t_leg_k[i];
        bool off = chart_hid(k);
        lv_obj_set_style_text_decor(t_leg_tx[i],
                                    off ? LV_TEXT_DECOR_STRIKETHROUGH
                                        : LV_TEXT_DECOR_NONE, 0);
        deck_style_text_color(t_leg_tx[i], off ? C(dim) : C(muted), 0);
        if (t_leg_sw[i])
            deck_style_bg_color(t_leg_sw[i],
                                      off ? C(dim) : sens_col(k), 0);
    }
}

/* modeldeki 10 dk'lik gecmisi grafige bas */
static void chart_reload(void) {
    if (!t_chart) return;
    for (int s = 0; s < SENS_N; s++) {
        if (!t_ser[s]) continue;
        /* gizlenen seriyi LVGL'ye de bildir (cizim maliyeti de dusuyor) */
        lv_chart_hide_series(t_chart, t_ser[s], chart_hid(s));
        for (int i = 0; i < TG_N; i++) {
            int16_t v = (i < M.tg_n) ? M.tg[s][i] : -1;
            lv_chart_set_value_by_id(t_chart, t_ser[s], i,
                                     v < 0 ? LV_CHART_POINT_NONE : v);
        }
    }
    lv_chart_refresh(t_chart);
    /* nozzle hedefi: kesikli yerine ince yari saydam accent cizgi */
    if (t_tgt_ln) {
        int tg = (M.heat_has[UI_HEAT_NOZZLE]) ? M.heat_tgt[UI_HEAT_NOZZLE] : 0;
        if (tg <= 0 || tg > 300 || chart_hid(UI_HEAT_NOZZLE)) {
            lv_obj_add_flag(t_tgt_ln, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_clear_flag(t_tgt_ln, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_pos(t_tgt_ln, 34, 46 + 150 - (tg * 150) / 300);
        }
    }
}

/* grafik ornekleyicisi: 10 sn'de bir TUM sensorleri tampona iter.
 * (60 nokta x 10 sn = son 10 dakika) */
static lv_timer_t *chart_tm;
static void chart_tick(lv_timer_t *t) {
    (void)t;
    bool any = false;
    for (int i = 0; i < SENS_N; i++) if (sens_seen(i)) any = true;
    if (!any) return;
    if (M.tg_n >= TG_N) {
        for (int i = 0; i < SENS_N; i++)
            memmove(&M.tg[i][0], &M.tg[i][1], (TG_N - 1) * sizeof(int16_t));
        M.tg_n = TG_N - 1;
    }
    for (int i = 0; i < SENS_N; i++)
        M.tg[i][M.tg_n] = sens_seen(i) ? (int16_t)sens_val(i) : -1;
    M.tg_n++;
    chart_reload();
}

/* 6. kart: kart alamayan sensorleri metin olarak listeler (max 4 satir) */
static void temp_rest_refresh(void) {
    if (!t_rest_l) return;
    sens_t L[SENS_N];
    int n = sens_list(L, SENS_N);
    char buf[160];
    size_t p = 0;
    buf[0] = 0;
    int shown = 0;
    for (int i = 5; i < n && shown < 4; i++, shown++) {
        char v[16];
        sens_str(v, sizeof(v), L[i].k);
        int w = snprintf(buf + p, sizeof(buf) - p, "%s%-4s %s",
                         shown ? "\n" : "", L[i].sh, v);
        if (w < 0 || (size_t)w >= sizeof(buf) - p) break;
        p += (size_t)w;
    }
    int rest = n - 5 - shown;
    if (rest > 0 && p < sizeof(buf) - 12)
        snprintf(buf + p, sizeof(buf) - p, "\n+%d more", rest);
    if (!buf[0]) {
        lbl_set(t_rest_l, "no other\nsensors");
        deck_style_text_color(t_rest_l, C(dim), 0);
    } else {
        lbl_set(t_rest_l, buf);
        deck_style_text_color(t_rest_l, C(ink), 0);
    }
}

/* tek sicaklik karti — demo: 122x100, baslik / buyuk deger / alt not / SET */
static void temp_card(lv_obj_t *pg, int x, int y, int slot, const sens_t *e) {
    lv_obj_t *c = mk_box(pg, x, y, 122, 100, false);
    if (slot >= 0 && slot < 5) t_card_k[slot] = e ? e->k : -1;
    if (!e) {   /* bu slota dusen sensor yok */
        Tk(c, 8, 8, "--");
        T(c, 8, 26, &lv_font_montserrat_22, C(dim), "--");
        Tdim(c, 8, 54, "not present");
        return;
    }
    Tk(c, 8, 8, e->cap);
    char v[16], s[24];
    sens_str(v, sizeof(v), e->k);
    sens_sub(s, sizeof(s), e->k);
    t_val[e->k] = T(c, 8, 26, &lv_font_montserrat_22, e->col, v);
    t_sub[e->k] = T(c, 8, 54, &lv_font_montserrat_12, C(muted), s);
    if (e->set) {
        static lv_event_cb_t setcbs[3] = { cb_np_nozzle, cb_np_bed,
                                           cb_np_chamber };
        if (e->k < 3) {
            /* the 106x24 SET strip was the only target; now the whole card */
            lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
            tap_fx(c);
            lv_obj_add_event_cb(c, setcbs[e->k], LV_EVENT_CLICKED, NULL);
            mk_btn(c, 8, 68, 106, 26, "SET", BK_DEF, &lv_font_montserrat_12,
                   setcbs[e->k], NULL);
        }
    }
}

/* 6. kart: OTHER — kalan sensorler metin olarak */
static void temp_rest_card(lv_obj_t *pg, int x, int y) {
    lv_obj_t *c = mk_box(pg, x, y, 122, 100, false);
    Tk(c, 8, 8, "OTHER");
    t_rest_l = T(c, 8, 26, &lv_font_montserrat_12, C(ink), "");
    lv_obj_set_width(t_rest_l, 106);
    lv_obj_set_style_text_line_space(t_rest_l, 5, 0);
    temp_rest_refresh();
}

/* legend tiklamasi: seriyi gizle/goster, maskeyi NVS'e yaz */
static void cb_legend(lv_event_t *e) {
    int k = (int)(intptr_t)lv_event_get_user_data(e);
    if (k < 0 || k >= SENS_N) return;
    chart_mask_toggle(k);
    legend_sync();
    chart_reload();
    char m[32];
    snprintf(m, sizeof(m), "%s: %s", chart_hid(k) ? "hidden" : "shown",
             sens_short(k));
    ui_toast(m);
}

/* ---------------- malzeme on ayarlari (ozellik 12) ----------------
 * Tek dokunusla nozzle + bed + part fan. Degerler yaygin baslangic
 * degerleri; kullanici sonrasinda numpad ile ince ayar yapabilir. */
typedef struct { const char *name; int noz, bed, fan; } mat_t;
#define MAT_N 5
static const mat_t MATS[MAT_N] = {
    { "PLA",   210,  60, 100 },
    { "PETG",  240,  85,  40 },
    { "ABS",   255, 100,   0 },
    { "ASA",   260, 100,   0 },
    { "TPU",   225,  50,  60 },
};
static int mat_pending = -1;
static void mat_apply(int i);
static void mat_confirm(void) { mat_apply(mat_pending); mat_pending = -1; }
static void mat_all_off(void) {
    deck_gcode("M104 S0");
    deck_gcode("M140 S0");
    deck_gcode("M141 S0");
    deck_gcode("M107");
    ui_set_fan(UI_FAN_PART, 0);
    ui_toast("All heaters off");
}
static void mat_apply(int i) {
    if (i < 0 || i >= MAT_N) return;
    const mat_t *m = &MATS[i];
    char g[40];
    snprintf(g, sizeof(g), "M104 S%d", m->noz);  deck_gcode(g);
    snprintf(g, sizeof(g), "M140 S%d", m->bed);  deck_gcode(g);
    snprintf(g, sizeof(g), "M106 S%d", (int)(m->fan * 2.55f + 0.5f));
    deck_gcode(g);
    ui_set_fan(UI_FAN_PART, m->fan);
    snprintf(g, sizeof(g), "%s: %dC / %dC / fan %d%%",
             m->name, m->noz, m->bed, m->fan);
    ui_toast(g);
}
static void cb_mat(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (i < 0 || i >= MAT_N) return;
    /* yanlislikla 260C basmayi engelle: onay iste */
    static char q[80];
    snprintf(q, sizeof(q), "Preheat %s? %dC / %dC\nAre you sure?",
             MATS[i].name, MATS[i].noz, MATS[i].bed);
    mat_pending = i;
    show_confirm(q, mat_confirm);
}
static void cb_mat_off(lv_event_t *e) {
    (void)e;
    show_confirm("Turn off all heaters?", mat_all_off);
}

static void build_temp(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_TEMP] = pg;
    t_tgt_ln = NULL;

    for (int i = 0; i < SENS_N; i++) {
        t_val[i] = NULL; t_sub[i] = NULL; t_ser[i] = NULL;
        t_leg_sw[i] = NULL; t_leg_tx[i] = NULL;
    }
    for (int i = 0; i < 5; i++) t_card_k[i] = -1;
    t_rest_l = NULL;
    t_leg_n = 0;

    sens_t L[SENS_N];
    int ns = sens_list(L, SENS_N);

    /* demo: 6 kart 122x100 — cx {12,142}, cy {12,120,228} */
    static const int cx[2] = { 12, 142 };
    static const int cy[3] = { 12, 120, 228 };
    for (int n = 0; n < 5; n++)
        temp_card(pg, cx[n % 2], cy[n / 2], n, (n < ns) ? &L[n] : NULL);
    temp_rest_card(pg, cx[1], cy[2]);
    t_ch_cur = NULL;

    /* ---------------- grafik ---------------- */
    lv_obj_t *gb = mk_box(pg, 274, 12, 514, 218, false);
    T(gb, 12, 10, &lv_font_montserrat_14, C(ink), "Last 10 min");
    /* legend: en fazla LEG_MAX sensor, tiklanabilir (gizli olan uzeri cizili).
     * Eski hali 37 px araliktaydi: dokunma alanlari birbirine yapisiyor ve
     * yanlis seri kapaniyordu. Simdi aralik sensor sayisina gore yayiliyor
     * (58..84 px) ve yazi montserrat_12 -> _14 buyudu. Kutu ici sinir x=504
     * (grafik 34+470); son etiket bunu asmiyor.                            */
    {
    const int LEG_MAX = 6, LEG_X0 = 126, LEG_R = 498, LEG_ITEM = 50;
    int lgn = (ns < LEG_MAX) ? ns : LEG_MAX;
    int pitch = (lgn > 1) ? (LEG_R - LEG_X0 - LEG_ITEM) / (lgn - 1) : 0;
    if (pitch > 84) pitch = 84;
    if (pitch < 58) pitch = 58;
    int hw = pitch - 6; if (hw > 62) hw = 62;
    for (int i = 0; i < lgn; i++) {
        int lx = LEG_X0 + i * pitch;
        lv_obj_t *sw = lv_obj_create(gb);
        lv_obj_set_size(sw, 12, 3);
        lv_obj_set_pos(sw, lx, 18);
        deck_style_bg_color(sw, L[i].col, 0);
        lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(sw, 0, 0);
        lv_obj_set_style_pad_all(sw, 0, 0);
        lv_obj_clear_flag(sw, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_t *tx = T(gb, lx + 17, 10, &lv_font_montserrat_14,
                         C(muted), L[i].sh);
        /* isaretten daha buyuk dokunma alani */
        lv_obj_t *ht = lv_obj_create(gb);
        lv_obj_set_size(ht, hw, 28);
        lv_obj_set_pos(ht, lx - 4, 5);
        lv_obj_set_style_bg_opa(ht, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(ht, 0, 0);
        lv_obj_set_style_pad_all(ht, 0, 0);
        lv_obj_clear_flag(ht, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_add_flag(ht, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(ht, cb_legend, LV_EVENT_CLICKED,
                            (void *)(intptr_t)L[i].k);
        t_leg_sw[t_leg_n] = sw;
        t_leg_tx[t_leg_n] = tx;
        t_leg_k[t_leg_n]  = L[i].k;
        t_leg_n++;
    }
    }
    legend_sync();
    /* 0/100/200/300 etiketleri */
    static const char *yl[4] = { "300", "200", "100", "0" };
    for (int i = 0; i < 4; i++)
        Tdim(gb, 8, 40 + i * 50, yl[i]);

    t_chart = lv_chart_create(gb);
    lv_obj_set_size(t_chart, 470, 150);
    lv_obj_set_pos(t_chart, 34, 46);
    lv_chart_set_type(t_chart, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(t_chart, TG_N);
    lv_chart_set_range(t_chart, LV_CHART_AXIS_PRIMARY_Y, 0, 300);
    lv_chart_set_div_line_count(t_chart, 4, 0);
    lv_chart_set_update_mode(t_chart, LV_CHART_UPDATE_MODE_SHIFT);
    lv_obj_set_style_bg_opa(t_chart, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(t_chart, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(t_chart, 0, LV_PART_MAIN);
    lv_obj_set_style_line_color(t_chart, C(line), LV_PART_MAIN);
    lv_obj_set_style_line_width(t_chart, 1, LV_PART_MAIN);
    lv_obj_set_style_size(t_chart, 0, 0, LV_PART_INDICATOR);
    /* TUM gorulen sensorler icin seri: legend ile aci/kapa edilir */
    for (int i = 0; i < ns; i++)
        t_ser[L[i].k] = lv_chart_add_series(t_chart, L[i].col,
                                            LV_CHART_AXIS_PRIMARY_Y);

    t_tgt_ln = lv_obj_create(gb);
    lv_obj_set_size(t_tgt_ln, 470, 1);
    deck_style_bg_color(t_tgt_ln, C(noz), 0);
    lv_obj_set_style_bg_opa(t_tgt_ln, LV_OPA_50, 0);
    lv_obj_set_style_border_width(t_tgt_ln, 0, 0);
    lv_obj_set_style_pad_all(t_tgt_ln, 0, 0);
    lv_obj_clear_flag(t_tgt_ln, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(t_tgt_ln, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(t_tgt_ln, LV_OBJ_FLAG_HIDDEN);

    Tdim(gb, 34, 198, "-10 min");
    TR(gb, 384, 198, 120, &lv_font_montserrat_12, C(dim), "now");

    /* ---------------- fanlar (demo: 274,238,514,86) ---------------- */
    lv_obj_t *fc = mk_box(pg, 274, 238, 514, 86, false);
    Tk(fc, 12, 9, "PART FAN");
    t_lb_part = TR(fc, 12, 8, 490, &lv_font_montserrat_14, C(fan), "0%");
    t_sl_part = mk_slim(fc, 12, 28, 490, false, cb_fan_part, NULL);
    Tk(fc, 12, 50, "AUX FAN");
    t_lb_aux = TR(fc, 12, 49, 490, &lv_font_montserrat_14, C(fan), "0%");
    t_sl_aux = mk_slim(fc, 12, 66, 490, false, cb_fan_aux, NULL);

    /* ---- modeldeki mevcut degerleri bas (kartlar sabit konumlu) ---- */
    for (int i = 0; i < ns; i++) {
        int k = L[i].k;
        if (!t_val[k]) continue;
        char tb[24];
        sens_str(tb, sizeof(tb), k);
        lbl_set(t_val[k], tb);
        if (t_sub[k]) {
            char sb[24];
            sens_sub(sb, sizeof(sb), k);
            lbl_set(t_sub[k], sb);
        }
    }
    temp_rest_refresh();
    lv_slider_set_value(t_sl_part, M.fan[UI_FAN_PART], LV_ANIM_OFF);
    lv_slider_set_value(t_sl_aux, M.fan[UI_FAN_AUX], LV_ANIM_OFF);
    lbl_fmt(t_lb_part, "%d%%", M.fan[UI_FAN_PART]);
    lbl_fmt(t_lb_aux, "%d%%", M.fan[UI_FAN_AUX]);

    /* -------- malzeme on ayarlari (demo: 12,332,776,42) -------- */
    lv_obj_t *mb = mk_box(pg, 12, 332, 776, 42, false);
    Tk(mb, 12, 14, "MATERIAL");
    for (int i = 0; i < MAT_N; i++) {
        lv_obj_t *b = mk_btn(mb, 80 + i * 116, 6, 108, 30, MATS[i].name,
                             BK_DEF, &lv_font_montserrat_14, cb_mat,
                             (void *)(intptr_t)i);
        (void)b;
    }
    mk_btn(mb, 80 + MAT_N * 116, 6, 108, 30, "ALL OFF", BK_DAN,
           &lv_font_montserrat_14, cb_mat_off, NULL);

    chart_reload();
}

/* ============================ SAYFA: MACROS ============================ */
static char pending_macro[128];
static void act_macro_run(void) {
    if (!pending_macro[0]) return;
    deck_gcode(pending_macro);
    ui_toast(pending_macro);
    pending_macro[0] = 0;
}
static void cb_macro_run(lv_event_t *e) {
    int idx = *(const int *)lv_event_get_user_data(e);
    if (idx < 0 || idx >= M.nmac) return;
    strlcpy(pending_macro, M.macros[idx], sizeof(pending_macro));
    char m[80];
    snprintf(m, sizeof(m), "Run %s?\nAre you sure?", pending_macro);
    show_confirm(m, act_macro_run);
}
static void cb_macro_refresh(lv_event_t *e) {
    (void)e;
    M.nmac = 0;
    mac_retry = 0;
    req_macros();
    lbl_set(mac_cnt, "loading...");
}
/* ortada donen yukleme animasyonu + ilerleme etiketi */
static void mk_loading(lv_obj_t *list, lv_obj_t **prog_out) {
    lv_obj_t *w = lv_obj_create(list);
    lv_obj_set_size(w, LV_PCT(100), 250);
    lv_obj_set_style_bg_opa(w, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(w, 0, 0);
    lv_obj_clear_flag(w, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *sp = lv_spinner_create(w);
    lv_obj_set_size(sp, 64, 64);
    lv_obj_align(sp, LV_ALIGN_CENTER, 0, -28);
    lv_obj_set_style_arc_color(sp, C(line), LV_PART_MAIN);
    lv_obj_set_style_arc_width(sp, 6, LV_PART_MAIN);
    lv_obj_set_style_arc_color(sp, C(accent), LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(sp, 6, LV_PART_INDICATOR);
    *prog_out = mk_label(w, &lv_font_montserrat_14, C(muted),
                         "Loading from hub...");
    lv_obj_align(*prog_out, LV_ALIGN_CENTER, 0, 30);
}

/* ============================ SAYFA: MACROS ============================
 * demo PAGES.macros — sekmeler(All/Favorites/Hidden) + arama + Edit modu
 * Favori/gizli bayraklari makro ADININ hash'i ile NVS'te saklanir; makro
 * listesi degisse bile isaretler yerinde kalir.                          */
#define MAC_FLAG_MAX 32
static uint32_t mf_fav[MAC_FLAG_MAX], mf_hid[MAC_FLAG_MAX];
static int mf_nfav, mf_nhid;

static uint32_t mac_hash(const char *s) {
    uint32_t h = 2166136261u;
    while (*s) { h ^= (uint8_t)*s++; h *= 16777619u; }
    return h;
}
static bool mf_has(const uint32_t *a, int n, uint32_t h) {
    for (int i = 0; i < n; i++) if (a[i] == h) return true;
    return false;
}
static void mf_add(uint32_t *a, int *n, uint32_t h) {
    if (mf_has(a, *n, h) || *n >= MAC_FLAG_MAX) return;
    a[(*n)++] = h;
}
static void mf_del(uint32_t *a, int *n, uint32_t h) {
    for (int i = 0; i < *n; i++) {
        if (a[i] != h) continue;
        for (int j = i; j < *n - 1; j++) a[j] = a[j + 1];
        (*n)--;
        return;
    }
}
/* hash listesinden model bayraklarini tazele (liste her gelisinde) */
static void macflags_apply(void) {
    for (int i = 0; i < M.nmac; i++) {
        uint32_t h = mac_hash(M.macros[i]);
        M.mac_fav[i] = mf_has(mf_fav, mf_nfav, h) ? 1 : 0;
        M.mac_hid[i] = mf_has(mf_hid, mf_nhid, h) ? 1 : 0;
    }
}
/* NVS'ten yuklenen bayraklar (ino cagirir) */
void ui_macflags_prefs(const uint32_t *fav, int nfav,
                       const uint32_t *hid, int nhid) {
    mf_nfav = (nfav > MAC_FLAG_MAX) ? MAC_FLAG_MAX : (nfav < 0 ? 0 : nfav);
    mf_nhid = (nhid > MAC_FLAG_MAX) ? MAC_FLAG_MAX : (nhid < 0 ? 0 : nhid);
    for (int i = 0; i < mf_nfav; i++) mf_fav[i] = fav[i];
    for (int i = 0; i < mf_nhid; i++) mf_hid[i] = hid[i];
    macflags_apply();
}

/* ---- goruntulenecek makro suzgeci ---- */
static bool mac_visible(int i) {
    if (mac_view == 2) {                       /* Hidden sekmesi */
        if (!M.mac_hid[i]) return false;
    } else {
        if (M.mac_hid[i]) return false;
        if (mac_view == 1 && !M.mac_fav[i]) return false;
    }
    if (mac_filter[0]) {
        /* buyuk/kucuk harf duyarsiz arama */
        const char *n = M.macros[i];
        int fl = (int)strlen(mac_filter), nl = (int)strlen(n);
        bool hit = false;
        for (int a = 0; a + fl <= nl && !hit; a++) {
            int k = 0;
            while (k < fl) {
                char c1 = n[a + k], c2 = mac_filter[k];
                if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
                if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
                if (c1 != c2) break;
                k++;
            }
            if (k == fl) hit = true;
        }
        if (!hit) return false;
    }
    return true;
}

static void cb_mac_tab(lv_event_t *e) {
    mac_view = (int)(intptr_t)lv_event_get_user_data(e);
    mac_page=0;
    macros_render();
}
static void cb_mac_edit(lv_event_t *e) {
    (void)e;
    mac_edit = !mac_edit;
    macros_render();
}
static void cb_mac_fav(lv_event_t *e) {
    int i = *(const int *)lv_event_get_user_data(e);
    if (i < 0 || i >= M.nmac) return;
    uint32_t h = mac_hash(M.macros[i]);
    if (M.mac_fav[i]) { M.mac_fav[i] = 0; mf_del(mf_fav, &mf_nfav, h); }
    else              { M.mac_fav[i] = 1; mf_add(mf_fav, &mf_nfav, h); }
    deck_macflags_save(mf_fav, mf_nfav, mf_hid, mf_nhid);
    macros_render();
}
static void cb_mac_hide(lv_event_t *e) {
    int i = *(const int *)lv_event_get_user_data(e);
    if (i < 0 || i >= M.nmac) return;
    uint32_t h = mac_hash(M.macros[i]);
    if (M.mac_hid[i]) { M.mac_hid[i] = 0; mf_del(mf_hid, &mf_nhid, h); }
    else              { M.mac_hid[i] = 1; mf_add(mf_hid, &mf_nhid, h); }
    deck_macflags_save(mf_fav, mf_nfav, mf_hid, mf_nhid);
    macros_render();
}
static void cb_mac_search(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    const char *t = lv_textarea_get_text(ta);
    strlcpy(mac_filter, t ? t : "", sizeof(mac_filter));
    mac_page=0;
    macros_render();
}
/* BUGFIX: LV_EVENT_FOCUSED sadece nesne bir lv_group icindeyse uretilir.
 * Bu projede hicbir giris grubu yok, dolayisiyla arama alanina dokununca
 * klavye hic acilmiyordu. Konsol/WiFi sayfalarindaki gibi CLICKED kullan. */
static void cb_mac_kb(lv_event_t *e) {
    (void)e;
    if (!mac_kb) return;
    lv_keyboard_set_textarea(mac_kb, mac_ta);
    lv_obj_clear_flag(mac_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(mac_kb);
}
static void cb_mac_kb_close(lv_event_t *e) {
    (void)e;
    if (mac_kb) lv_obj_add_flag(mac_kb, LV_OBJ_FLAG_HIDDEN);
    if (mac_ta) lv_obj_clear_state(mac_ta, LV_STATE_FOCUSED);
}

static void macros_page_controls(void) {
    int total=0;for(int i=0;i<M.nmac;++i) if(mac_visible(i)) ++total;
    mac_pages=(total+23)/24;if(mac_pages<1) mac_pages=1;
    if(mac_page>=mac_pages) mac_page=mac_pages-1;if(mac_page<0) mac_page=0;
    lbl_fmt(mac_page_label,"%d / %d",mac_page+1,mac_pages);
    if(mac_prev) {if(mac_page==0) lv_obj_add_state(mac_prev,LV_STATE_DISABLED);else lv_obj_remove_state(mac_prev,LV_STATE_DISABLED);}
    if(mac_next) {if(mac_page+1>=mac_pages) lv_obj_add_state(mac_next,LV_STATE_DISABLED);else lv_obj_remove_state(mac_next,LV_STATE_DISABLED);}
}
static void cb_mac_page(lv_event_t *e) {
    int next=mac_page+(int)(intptr_t)lv_event_get_user_data(e);
    if(next<0 || next>=mac_pages) return;
    uint32_t started=lv_tick_get();mac_page=next;
    macros_page_controls();macros_window_update();
    printf("[macros] page=%d/%d update=%lu ms\n",mac_page+1,mac_pages,(unsigned long)(lv_tick_get()-started));
}
static void macros_render(void) {
    if (!mac_list) return;
    macros_page_controls();
    int scroll = lv_obj_get_scroll_y(mac_list);
    if (scroll < 0) scroll = 0;
    mac_window_row = scroll / 46;
    const int first_row = mac_window_row > 0 ? mac_window_row - 1 : 0;
    const int last_row = mac_window_row + 282 / 46 + 2;
    lv_obj_clean(mac_list);
    memset(macro_cells, 0, sizeof(macro_cells));
    mac_prog = NULL;

    /* ---- sekme sayaclari ---- */
    int n_all = 0, n_fav = 0, n_hid = 0;
    for (int i = 0; i < M.nmac; i++) {
        if (M.mac_hid[i]) { n_hid++; continue; }
        n_all++;
        if (M.mac_fav[i]) n_fav++;
    }
    if (mac_tab_lbl[0]) lbl_fmt(mac_tab_lbl[0], "All %d", n_all);
    if (mac_tab_lbl[1]) lbl_fmt(mac_tab_lbl[1], "Fav %d", n_fav);
    if (mac_tab_lbl[2]) lbl_fmt(mac_tab_lbl[2], "Hidden %d", n_hid);
    for (int t = 0; t < 3; t++) {
        if (!mac_tab[t]) continue;
        bool on = (mac_view == t);
        deck_style_bg_color(mac_tab[t], on ? C(sel) : C(card2), 0);
        deck_style_border_color(mac_tab[t], on ? C(accent) : C(line), 0);
        if (mac_tab_lbl[t])
            deck_style_text_color(mac_tab_lbl[t],
                                        on ? C(accent) : C(ink), 0);
    }
    if (mac_edit_lbl) {
        lbl_set(mac_edit_lbl, mac_edit ? LV_SYMBOL_OK " Done"
                                       : LV_SYMBOL_EDIT " Edit");
        deck_style_text_color(mac_edit_lbl,
                                    mac_edit ? C(accent) : C(ink), 0);
    }
    if (mac_cnt) lbl_fmt(mac_cnt, "%d macros", M.nmac);
    if (mac_hint)
        lbl_set(mac_hint, mac_edit
            ? "* = favorite, eye = hide. Saved by name hash, survives list changes."
            : "Favorites tab opens by default whenever at least one macro is starred.");

    /* ---- bos / yukleniyor ---- */
    if (M.nmac == 0) {
        if (M.mac_loading) {
            mk_loading(mac_list, &mac_prog);
        } else {
            lv_obj_t *l = mk_label(mac_list, &lv_font_montserrat_14, C(muted),
                                   "No macros (tap refresh)");
            lv_obj_set_pos(l, 12, 20);
        }
        return;
    }

    /* ---- 4 sutunlu satir izgarasi ---- */
    int slot = 0;
    for (int i=0; i<M.nmac; ++i) if (mac_visible(i)) ++slot;
    for (int pool=0; pool<24; ++pool) {
        list_cell_t *cell=&macro_cells[pool];
        cell->index=-1; cell->slot=-1;
        int i=0;
        lv_obj_t *r = lv_button_create(mac_list);
        lv_obj_add_style(r, &ST_BTN, 0);
        lv_obj_add_style(r, &ST_BTN_PR, LV_STATE_PRESSED);
        lv_obj_set_size(r, 188, 40);
        lv_obj_set_pos(r, (pool % 4) * 194, (pool / 4) * 46);
        /* demo: satirlar kart (card) zeminli, buton degil */
        deck_style_bg_color(r, C(card), 0);
        lv_obj_set_style_radius(r, 10, 0);
        if (!mac_edit)
            lv_obj_add_event_cb(r, cb_macro_run, LV_EVENT_CLICKED,
                                (void *)&cell->index);

        lv_obj_t *n = mk_label(r, &lv_font_montserrat_14,
                               M.mac_hid[i] ? C(dim) : C(ink), M.macros[i]);
        lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
        lv_obj_set_size(n, mac_edit ? 100 : 156, lv_font_get_line_height(&lv_font_montserrat_14));
        lv_obj_set_pos(n, 8, 12);


        if (mac_edit) {
            lv_obj_t *fb = mk_btn(r, 112, 4, 32, 32, "*",
                                  M.mac_fav[i] ? BK_ON : BK_DEF,
                                  &lv_font_montserrat_16, cb_mac_fav,
                                  (void *)&cell->index);
            cell->fav=fb;
            cell->hide=mk_btn(r, 148, 4, 32, 32,
                   M.mac_hid[i] ? LV_SYMBOL_EYE_CLOSE : LV_SYMBOL_EYE_OPEN,
                   M.mac_hid[i] ? BK_ON : BK_DEF, &lv_font_montserrat_14,
                   cb_mac_hide, (void *)&cell->index);
        } else {
            cell->star=TR(r, 166, 12, 16, &lv_font_montserrat_14, C(accent), "*");
        }
        cell->row=r; cell->name=n;
    }

    macros_window_update();
    if (slot == 0) {
        lv_obj_t *l = mk_label(mac_list, &lv_font_montserrat_14, C(muted),
                               mac_view == 1 ? "No favorites yet - tap Edit"
                                             : "Nothing here");
        lv_obj_set_pos(l, 12, 20);
    }
}

static void build_macros(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_MACRO] = pg;

    mac_view = 1; /* Always open Favorites, including an empty favorites list. */
    mac_edit = false;
    mac_filter[0] = 0;mac_page=0;

    /* ---- sekmeler ---- */
    static const int tw[3] = { 64, 88, 88 };
    static const int tx[3] = { 12, 84, 180 };
    for (int t = 0; t < 3; t++) {
        mac_tab[t] = mk_btn(pg, tx[t], 12, tw[t], 44, NULL, BK_DEF, NULL,
                            cb_mac_tab, (void *)(intptr_t)t);
        mac_tab_lbl[t] = mk_label(mac_tab[t], &lv_font_montserrat_12, C(ink),
                                  "-");
        lv_obj_center(mac_tab_lbl[t]);
    }

    /* ---- arama ---- */
    lv_obj_t *sb = mk_box(pg, 280, 12, 200, 44, false);
    mac_ta = lv_textarea_create(sb);
    lv_obj_set_size(mac_ta, 176, 40);
    lv_obj_set_pos(mac_ta, 12, 0);
    lv_textarea_set_one_line(mac_ta, true);
    lv_textarea_set_placeholder_text(mac_ta, "Search macro...");
    lv_obj_set_style_bg_opa(mac_ta, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(mac_ta, 0, 0);
    lv_obj_set_style_pad_all(mac_ta, 0, 0);
    lv_obj_set_style_pad_top(mac_ta, 11, 0);    /* dikeyde ortala, sola dayali */
    deck_style_text_color(mac_ta, C(ink), 0);
    lv_obj_set_style_text_font(mac_ta, &lv_font_montserrat_12, 0);
    lv_obj_add_event_cb(mac_ta, cb_mac_search, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(mac_ta, cb_mac_kb, LV_EVENT_CLICKED, NULL);
    /* kutuya (textarea'nin cevresindeki alana) dokunmak da klavyeyi acsin */
    lv_obj_add_event_cb(sb, cb_mac_kb, LV_EVENT_CLICKED, NULL);

    mac_prev=mk_btn(pg,492,12,40,44,LV_SYMBOL_LEFT,BK_DEF,&lv_font_montserrat_14,cb_mac_page,(void *)(intptr_t)-1);
    mac_page_label=mk_label(pg,&lv_font_montserrat_14,C(ink),"1 / 1");
    lv_obj_set_pos(mac_page_label,536,26);lv_obj_set_width(mac_page_label,68);
    lv_obj_set_style_text_align(mac_page_label,LV_TEXT_ALIGN_CENTER,0);
    mac_next=mk_btn(pg,608,12,40,44,LV_SYMBOL_RIGHT,BK_DEF,&lv_font_montserrat_14,cb_mac_page,(void *)(intptr_t)1);
    /* ---- Edit / Done ---- */
    lv_obj_t *eb = mk_btn(pg, 660, 12, 128, 44, NULL, BK_DEF, NULL,
                          cb_mac_edit, NULL);
    mac_edit_lbl = mk_label(eb, &lv_font_montserrat_14, C(ink),
                            LV_SYMBOL_EDIT " Edit");
    lv_obj_center(mac_edit_lbl);

    /* ---- liste ---- */
    mac_cnt = NULL;
    mac_list = lv_obj_create(pg);
    lv_obj_set_size(mac_list, 776, 282);
    lv_obj_set_pos(mac_list, 12, 68);
    lv_obj_set_style_bg_opa(mac_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(mac_list, 0, 0);
    lv_obj_set_style_pad_all(mac_list, 0, 0);
    lv_obj_remove_flag(mac_list,LV_OBJ_FLAG_SCROLLABLE);

    mac_hint = Tdim(pg, 12, 362,
        "Favorites tab opens by default whenever at least one macro is starred.");

    /* ---- klavye (sayfaya bagli; sayfa yikilinca birlikte gider) ---- */
    /* BUGFIX: lv_keyboard yapicisi nesneyi BOTTOM_MID'e hizalar. Ardindan
     * lv_obj_set_pos(0,206) demek "sayfanin ALTINDAN 206 px asagi" demektir;
     * klavye ekran disina kaciyordu. Konsol/WiFi sayfalari zaten
     * lv_obj_align(BOTTOM_MID) kullandigi icin orada sorun yoktu. */
    mac_kb = lv_keyboard_create(pg);
    lv_obj_set_size(mac_kb, 800, 180);
    lv_obj_align(mac_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    deck_style_bg_color(mac_kb, C(field), LV_PART_MAIN);
    deck_style_bg_color(mac_kb, C(card2), LV_PART_ITEMS);
    deck_style_border_color(mac_kb, C(line), LV_PART_ITEMS);
    lv_obj_set_style_border_width(mac_kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_radius(mac_kb, 8, LV_PART_ITEMS);
    deck_style_text_color(mac_kb, C(ink), LV_PART_ITEMS);
    lv_keyboard_set_textarea(mac_kb, mac_ta);
    lv_obj_add_flag(mac_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(mac_kb, cb_mac_kb_close, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(mac_kb, cb_mac_kb_close, LV_EVENT_CANCEL, NULL);

    macros_render();
}

/* ============================ SAYFA: FILES ============================ */
static char pending_print[512];
static void act_do_print(void) {
    char g[560];
    snprintf(g, sizeof(g), "SDCARD_PRINT_FILE FILENAME=\"%s\"", pending_print);
    deck_gcode(g);
    ui_toast("Print requested");
    show_page(PG_HOME);
}
static void cb_file_print(lv_event_t *e) {
    int idx = *(const int *)lv_event_get_user_data(e);
    if (idx < 0 || idx >= M.nfil) return;
    strlcpy(pending_print, M.files[idx], sizeof(pending_print));
    char q[560];
    snprintf(q, sizeof(q), "Print %s?", pending_print);
    show_confirm(q, act_do_print);
}
static char pending_del[512];
static void act_do_del(void) {
    char r[560];
    snprintf(r, sizeof(r), "del:%s", pending_del);
    deck_request(r);
    /* iyimser sil: dosyayi listeden HEMEN kaldir (cevap del_ok gelmezse
     * bir sonraki liste yenilemesinde geri gelir) */
    for (int i = 0; i < M.nfil; i++) {
        if (strcmp(M.files[i], pending_del) != 0) continue;
        for (int j = i; j < M.nfil - 1; j++)
            strcpy(M.files[j], M.files[j + 1]);
        M.nfil--;
        break;
    }
    files_render();
    ui_toast("Deleting...");
}
static void cb_file_del(lv_event_t *e) {
    int idx = *(const int *)lv_event_get_user_data(e);
    if (idx < 0 || idx >= M.nfil) return;
    strlcpy(pending_del, M.files[idx], sizeof(pending_del));
    char q[560];
    snprintf(q, sizeof(q), "Delete %s?", pending_del);
    show_confirm(q, act_do_del);
}
static void cb_file_refresh(lv_event_t *e) {
    (void)e;
    M.nfil = 0; fil_page=0;
    fil_retry = 0;
    req_files();
    files_render();
}

/* BUGFIX: bkz. cb_mac_kb - FOCUSED yerine CLICKED */
static void cb_files_kb(lv_event_t *e) {
    (void)e;
    if (!fil_kb) return;
    lv_keyboard_set_textarea(fil_kb, fil_ta);
    lv_obj_clear_flag(fil_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(fil_kb);
}
static void cb_files_kb_close(lv_event_t *e) {
    (void)e;
    if (fil_kb) lv_obj_add_flag(fil_kb, LV_OBJ_FLAG_HIDDEN);
    if (fil_ta) lv_obj_clear_state(fil_ta, LV_STATE_FOCUSED);
}
static void cb_files_search(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    const char *t = lv_textarea_get_text(ta);
    strlcpy(fil_filter, t ? t : "", sizeof(fil_filter));
    fil_page=0;
    files_render();
}
static bool file_visible(int i) {
    if (!fil_filter[0]) return true;
    const char *n = M.files[i];
    int fl = (int)strlen(fil_filter), nl = (int)strlen(n);
    for (int a = 0; a + fl <= nl; a++) {
        int k = 0;
        while (k < fl) {
            char c1 = n[a + k], c2 = fil_filter[k];
            if (c1 >= 'a' && c1 <= 'z') c1 -= 32;
            if (c2 >= 'a' && c2 <= 'z') c2 -= 32;
            if (c1 != c2) break;
            k++;
        }
        if (k == fl) return true;
    }
    return false;
}
/* dosya adina dokununca on-izleme (pre-print) sayfasi */
static void cb_file_open(lv_event_t *e) {
    int idx = *(const int *)lv_event_get_user_data(e);
    if (idx < 0 || idx >= M.nfil) return;
    strlcpy(M.pp_name, M.files[idx], sizeof(M.pp_name));
    char r[560];
    snprintf(r, sizeof(r), "meta:%s", M.pp_name);
    deck_request(r);
    /* Spoolman: bu baski kac gram filament ister + guncel makara durumu */
    M.pp_need_g = -1;
    snprintf(r, sizeof(r), "need:%s", M.pp_name);
    deck_request(r);
    /* Spoolman integration is not enabled in this build. */
    show_page(PG_PREPRINT);
}
static void cb_file_queue_add(lv_event_t *e) {
    int idx = *(const int *)lv_event_get_user_data(e);
    if (idx < 0 || idx >= M.nfil) return;
    char r[560];
    snprintf(r, sizeof(r), "q_add:%s", M.files[idx]);
    deck_request(r);
    ui_toast("Queue request sent");
}
static void cb_goto_queue(lv_event_t *e) { (void)e; show_page(PG_QUEUE); }

static void files_page_controls(void) {
    int total=0;
    for(int i=0;i<M.nfil;++i) if(file_visible(i)) ++total;
    fil_pages=(total+4)/5; if(fil_pages<1) fil_pages=1;
    if(fil_page>=fil_pages) fil_page=fil_pages-1;
    if(fil_page<0) fil_page=0;
    lbl_fmt(fil_page_label,"%d / %d",fil_page+1,fil_pages);
    if(fil_prev) { if(fil_page==0) lv_obj_add_state(fil_prev,LV_STATE_DISABLED); else lv_obj_remove_state(fil_prev,LV_STATE_DISABLED); }
    if(fil_next) { if(fil_page+1>=fil_pages) lv_obj_add_state(fil_next,LV_STATE_DISABLED); else lv_obj_remove_state(fil_next,LV_STATE_DISABLED); }
}
static void cb_files_page(lv_event_t *e) {
    int next=fil_page+(int)(intptr_t)lv_event_get_user_data(e);
    if(next<0 || next>=fil_pages) return;
    uint32_t started=lv_tick_get();
    fil_page=next;
    files_page_controls();
    files_window_update();
    printf("[files] page=%d/%d update=%lu ms\n",fil_page+1,fil_pages,(unsigned long)(lv_tick_get()-started));
}
static void files_render(void) {
    if (!fil_list) return;
    files_page_controls();
    int scroll = lv_obj_get_scroll_y(fil_list);
    if (scroll < 0) scroll = 0;
    fil_window_row = scroll / 62;
    const int first_row = fil_window_row > 0 ? fil_window_row - 1 : 0;
    const int last_row = fil_window_row + 306 / 62 + 2;
    lv_obj_clean(fil_list);
    memset(file_cells, 0, sizeof(file_cells));
    fil_prog = NULL;
    if (M.nfil == 0) {
        if (M.fil_loading) {
            mk_loading(fil_list, &fil_prog);
        } else {
            lv_obj_t *l = mk_label(fil_list, &lv_font_montserrat_14, C(muted),
                                   "No files (tap refresh)");
            lv_obj_set_pos(l, 12, 20);
        }
        return;
    }
    int slot = 0;
    for (int i=0; i<M.nfil; ++i) if (file_visible(i)) ++slot;
    for (int pool=0; pool<5; ++pool) {
        list_cell_t *cell=&file_cells[pool];
        cell->index=-1; cell->slot=-1;
        int i=0;
        lv_obj_t *r = mk_box(fil_list, 0, pool * 62, 776, 56, false);
        /* BUGFIX: pre-print sayfasi acilmiyordu. Olay yalnizca ad etiketine
         * bagliydi; etiket 530x17 px, yani parmakla vurulmasi zor bir serit.
         * Satirin geri kalani (kutu, onizleme karesi, ipucu yazisi) basiyi
         * yiyip hicbir sey yapmiyordu. Artik TUM satir pre-print aciyor;
         * sagdaki 3 buton kendi olaylarini aliyor (EVENT_BUBBLE kapali). */
        lv_obj_add_event_cb(r, cb_file_open, LV_EVENT_CLICKED,
                            (void *)&cell->index);

        /* kucuk onizleme kutusu — tiklamayi satira birak */
        lv_obj_t *th = mk_box(r, 10, 8, 40, 40, true);
        lv_obj_clear_flag(th, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_t *tl = mk_label(th, &lv_font_montserrat_12, C(dim), "img");
        lv_obj_center(tl);

        lv_obj_t *nm = mk_label(r, &lv_font_montserrat_14, C(ink), M.files[i]);
        lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
        lv_obj_set_size(nm, 530, lv_font_get_line_height(&lv_font_montserrat_14));
        lv_obj_set_pos(nm, 60, 11);
        lv_obj_add_flag(nm, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(nm, cb_file_open, LV_EVENT_CLICKED,
                            (void *)&cell->index);
        Tdim(r, 60, 33, "tap row for details");

        lv_obj_t *pb2 = mk_btn(r, 660, 8, 48, 40, NULL, BK_DEF, NULL,
                               cb_file_print, (void *)&cell->index);
        lv_obj_center(mk_label(pb2, &lv_font_montserrat_14, C(accent),
                               LV_SYMBOL_PLAY));
        lv_obj_t *db2 = mk_btn(r, 718, 8, 48, 40, NULL, BK_DEF, NULL,
                               cb_file_del, (void *)&cell->index);
        lv_obj_center(mk_label(db2, &lv_font_montserrat_14, C(accent),
                               LV_SYMBOL_TRASH));
        cell->row=r; cell->name=nm;
    }

    files_window_update();
    if (slot == 0) {
        lv_obj_t *l = mk_label(fil_list, &lv_font_montserrat_14, C(muted),
                               "No match");
        lv_obj_set_pos(l, 12, 20);
    }
}

static void build_files(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_FILES] = pg;
    fil_filter[0] = 0; fil_page=0;

    /* ---- arama ---- */
    lv_obj_t *sb = mk_box(pg, 12, 12, 264, 44, false);
    fil_ta = lv_textarea_create(sb);
    lv_obj_set_size(fil_ta, 240, 40);
    lv_obj_set_pos(fil_ta, 12, 0);
    lv_textarea_set_one_line(fil_ta, true);
    lv_textarea_set_placeholder_text(fil_ta, "Search...");
    lv_obj_set_style_bg_opa(fil_ta, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(fil_ta, 0, 0);
    lv_obj_set_style_pad_all(fil_ta, 0, 0);
    lv_obj_set_style_pad_top(fil_ta, 11, 0);    /* dikeyde ortala, sola dayali */
    deck_style_text_color(fil_ta, C(ink), 0);
    lv_obj_set_style_text_font(fil_ta, &lv_font_montserrat_12, 0);
    lv_obj_add_event_cb(fil_ta, cb_files_search, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(fil_ta, cb_files_kb, LV_EVENT_CLICKED, NULL);
    /* kutuya dokunmak da klavyeyi acsin */
    lv_obj_add_event_cb(sb, cb_files_kb, LV_EVENT_CLICKED, NULL);

    fil_prev=mk_btn(pg,288,12,48,44,LV_SYMBOL_LEFT,BK_DEF,&lv_font_montserrat_16,cb_files_page,(void *)(intptr_t)-1);
    fil_page_label=mk_label(pg,&lv_font_montserrat_14,C(ink),"1 / 1");
    lv_obj_set_pos(fil_page_label,344,26);lv_obj_set_width(fil_page_label,108);
    lv_obj_set_style_text_align(fil_page_label,LV_TEXT_ALIGN_CENTER,0);
    fil_next=mk_btn(pg,460,12,48,44,LV_SYMBOL_RIGHT,BK_DEF,&lv_font_montserrat_16,cb_files_page,(void *)(intptr_t)1);
    mk_btn(pg, 672, 12, 116, 44, LV_SYMBOL_REFRESH " Refresh", BK_DEF,
           &lv_font_montserrat_12, cb_file_refresh, NULL);

    fil_list = lv_obj_create(pg);
    lv_obj_set_size(fil_list, 776, 306);
    lv_obj_set_pos(fil_list, 12, 68);
    lv_obj_set_style_bg_opa(fil_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(fil_list, 0, 0);
    lv_obj_set_style_pad_all(fil_list, 0, 0);
    lv_obj_remove_flag(fil_list,LV_OBJ_FLAG_SCROLLABLE);

    /* BUGFIX: bkz. build_macros - set_pos yerine BOTTOM_MID hizalama */
    fil_kb = lv_keyboard_create(pg);
    lv_obj_set_size(fil_kb, 800, 180);
    lv_obj_align(fil_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    deck_style_bg_color(fil_kb, C(field), LV_PART_MAIN);
    deck_style_bg_color(fil_kb, C(card2), LV_PART_ITEMS);
    deck_style_border_color(fil_kb, C(line), LV_PART_ITEMS);
    lv_obj_set_style_border_width(fil_kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_radius(fil_kb, 8, LV_PART_ITEMS);
    deck_style_text_color(fil_kb, C(ink), LV_PART_ITEMS);
    lv_keyboard_set_textarea(fil_kb, fil_ta);
    lv_obj_add_flag(fil_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(fil_kb, cb_files_kb_close, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(fil_kb, cb_files_kb_close, LV_EVENT_CANCEL, NULL);

    files_render();
}

/* ============================ SAYFA: PRE-PRINT ============================
 * demo PAGES.preprint — baslamadan once ozet                             */
static void act_pp_print(void) {
    char g[560];
    snprintf(g, sizeof(g), "SDCARD_PRINT_FILE FILENAME=\"%s\"", M.pp_name);
    deck_gcode(g);
    ui_toast("Print requested");
    show_page(PG_HOME);
}
static void cb_pp_start(lv_event_t *e) {
    (void)e;
    char q[128];
    /* Spoolman: filament yetmiyorsa bunu baslamadan ONCE soyle */
    if (M.pp_spool_g >= 0 && M.pp_need_g >= 0 && M.pp_spool_g < M.pp_need_g) {
        snprintf(q, sizeof(q),
                 "Not enough filament: %d g left, %d g needed (%d g short). "
                 "Print anyway?",
                 M.pp_spool_g, M.pp_need_g, M.pp_need_g - M.pp_spool_g);
    } else {
        snprintf(q, sizeof(q), "Print %s?", M.pp_name);
    }
    show_confirm(q, act_pp_print);
}
static void cb_pp_preheat(lv_event_t *e) {
    (void)e;
    deck_gcode("PREHEAT_FOR_PRINT");
    ui_toast("Preheating");
}
static void cb_goto_files(lv_event_t *e) { (void)e; show_page(PG_FILES); }

/* Spoolman satiri: makara adi, kalan gram, yeter/yetmez rozeti */
static void pp_spool_refresh(void) {
    if (pp_sw && M.pp_col)
        deck_style_bg_color(pp_sw, lv_color_hex(M.pp_col), 0);
    if (pp_spool_lbl)
        lbl_set(pp_spool_lbl, M.pp_spool[0] ? M.pp_spool : "Spool: unknown");
    if (pp_left_lbl) {
        if (M.pp_spool_g >= 0) lbl_fmt(pp_left_lbl, "%d g left", M.pp_spool_g);
        else                   lbl_set(pp_left_lbl, "-- g left");
    }
    if (pp_spool_bar)
        lv_bar_set_value(pp_spool_bar, M.pp_spool_left, LV_ANIM_OFF);
    if (pp_enough) {
        lv_obj_t *l = lv_obj_get_child(pp_enough, 0);
        /* -1: bilinmiyor -> notr; aksi halde yeter/yetmez */
        int known = (M.pp_spool_g >= 0 && M.pp_need_g >= 0);
        int ok    = known && M.pp_spool_g >= M.pp_need_g;
        lv_color_t col = !known ? C(muted) : (ok ? C(good) : C(bad));
        deck_style_border_color(pp_enough, !known ? C(line) : col, 0);
        if (l) {
            deck_style_text_color(l, col, 0);
            if (!known)   lbl_set(l, "spool ?");
            else if (ok)  lbl_set(l, LV_SYMBOL_OK " enough");
            else          lbl_fmt(l, LV_SYMBOL_WARNING " need %d g",
                                  M.pp_need_g - M.pp_spool_g);
        }
    }
    if (pp_mod_lbl) lbl_set(pp_mod_lbl, M.pp_mod);
}

void ui_set_spool_ex(const char *name, int left_pct, int grams, int need_g,
                     uint32_t color) {
    if (name) strlcpy(M.pp_spool, name, sizeof(M.pp_spool));
    M.pp_spool_left = left_pct;
    M.pp_spool_g    = grams;
    if (need_g >= 0) M.pp_need_g = need_g;
    M.pp_col        = color;
    pp_spool_refresh();
}
void ui_set_pp_modified(const char *s) {
    if (s) strlcpy(M.pp_mod, s, sizeof(M.pp_mod));
    if (pp_mod_lbl) lbl_set(pp_mod_lbl, M.pp_mod);
}
void ui_set_need_g(int grams) {
    M.pp_need_g = grams;
    pp_spool_refresh();
}

/* ==================== SAYFA: SPOOLMAN (PG_SPOOL) ====================
 * Eskiden modal idi, artik kendi sayfasi. Sol: aktif makara + bu baskinin
 * ihtiyaci. Sag: Spoolman listesi; satira dokunmak aktif makarayi degistirir
 * ('req=spool:<id>' -> bridge -> SET_ACTIVE_SPOOL).                        */
static void spm_pick_cb(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (i < 0 || i >= M.nspool) return;
    char r[24];
    snprintf(r, sizeof(r), "spool:%d", M.spool_id[i]);
    /* modeli hemen guncelle: bridge onayi gecikse de ekran dogru gorunsun */
    M.spool_act = M.spool_id[i];
    strlcpy(M.pp_spool, M.spool_nm[i], sizeof(M.pp_spool));
    M.pp_spool_g = M.spool_gr[i];
    M.pp_col     = M.spool_cl[i];
    deck_request(r);
    spool_refresh();
    pp_spool_refresh();
    ui_toast("Spool selected");
}
static void spm_clear_cb(lv_event_t *e) {
    (void)e;
    M.spool_act  = -1;
    M.pp_spool[0] = 0;
    M.pp_spool_g = -1;
    M.pp_col     = 0;
    deck_gcode("CLEAR_ACTIVE_SPOOL");
    spool_refresh();
    pp_spool_refresh();
    ui_toast("Active spool cleared");
}
static void spm_reload_cb(lv_event_t *e) {
    (void)e;
    M.spool_loading = true;
    spm_render();
    /* Spoolman integration is not enabled in this build. */
    ui_toast("Asking Moonraker...");
}
static void spm_render(void) {
    if (!spm_list) return;
    lv_obj_clean(spm_list);
    if (M.spool_loading) {
        lv_obj_t *l = mk_label(spm_list, &lv_font_montserrat_14, C(muted),
                               "loading spools...");
        lv_obj_set_width(l, LV_PCT(100));
        return;
    }
    if (M.nspool <= 0) {
        lv_obj_t *l = mk_label(spm_list, &lv_font_montserrat_14, C(muted),
                               "No spools. Is Spoolman enabled in Moonraker?");
        lv_obj_set_width(l, LV_PCT(100));
        lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
        return;
    }
    for (int i = 0; i < M.nspool; i++) {
        bool act = (M.spool_id[i] == M.spool_act);
        lv_obj_t *row = mk_btn(spm_list, 0, 0, 360, 40, "",
                               act ? BK_ON : BK_DEF, &lv_font_montserrat_14,
                               spm_pick_cb, (void *)(intptr_t)i);
        lv_obj_set_style_pad_hor(row, 10, 0);
        lv_obj_t *ol = lv_obj_get_child(row, 0);
        if (ol) lv_obj_add_flag(ol, LV_OBJ_FLAG_HIDDEN);

        lv_obj_t *sw = lv_obj_create(row);
        lv_obj_set_size(sw, 14, 14);
        lv_obj_align(sw, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_set_style_radius(sw, 3, 0);
        lv_obj_set_style_pad_all(sw, 0, 0);
        lv_obj_set_style_border_width(sw, 1, 0);
        deck_style_border_color(sw, C(line), 0);
        lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, 0);
        deck_style_bg_color(sw, M.spool_cl[i]
                                  ? lv_color_hex(M.spool_cl[i]) : C(card2), 0);
        lv_obj_clear_flag(sw, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(sw, LV_OBJ_FLAG_CLICKABLE);

        lv_obj_t *nm = mk_label(row, &lv_font_montserrat_14, C(ink),
                                M.spool_nm[i]);
        lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
        lv_obj_set_width(nm, 236);
        lv_obj_align(nm, LV_ALIGN_LEFT_MID, 24, 0);

        char gb[24];
        if (M.spool_gr[i] >= 0) snprintf(gb, sizeof(gb), "%d g", M.spool_gr[i]);
        else                    strcpy(gb, "-- g");
        /* baski bu makarayi bitiriyorsa gramaji kirmizi goster */
        bool low = (M.pp_need_g >= 0 && M.spool_gr[i] >= 0
                    && M.spool_gr[i] < M.pp_need_g);
        lv_obj_t *gl = mk_label(row, &lv_font_montserrat_12,
                                low ? C(bad) : C(muted), gb);
        lv_obj_align(gl, LV_ALIGN_RIGHT_MID, 0, 0);
    }
}

/* sol karti modele gore tazele */
static void spool_refresh(void) {
    if (!s_name) { spm_render(); return; }
    bool has = (M.pp_spool[0] != 0);
    if (s_chip)
        deck_style_bg_color(s_chip, (has && M.pp_col)
                                  ? lv_color_hex(M.pp_col) : C(card2), 0);
    lbl_set(s_name, has ? M.pp_spool : "No spool selected");
    deck_style_text_color(s_name, has ? C(ink) : C(dim), 0);
    if (s_vend) {
        if (has && M.spool_act >= 0)
            lbl_fmt(s_vend, "id %d  -  tracked by Spoolman", M.spool_act);
        else
            lbl_set(s_vend, "pick one from the list");
    }
    if (s_gram) {
        if (M.pp_spool_g >= 0) lbl_fmt(s_gram, "%d g", M.pp_spool_g);
        else                   lbl_set(s_gram, "-- g");
    }
    int pct = 0;
    if (M.pp_spool_g >= 0) {
        pct = (M.pp_spool_g + 5) / 10;          /* 1 kg makaraya gore % */
        if (pct < 0) pct = 0;
        if (pct > 100) pct = 100;
    }
    if (s_bar)   lv_bar_set_value(s_bar, pct, LV_ANIM_OFF);
    if (s_pct_l) lbl_fmt(s_pct_l, "%d%% of a 1 kg spool", pct);
    if (s_need_l) {
        if (M.pp_need_g >= 0) lbl_fmt(s_need_l, "%d g", M.pp_need_g);
        else                  lbl_set(s_need_l, "-- g");
    }
    bool low = (has && M.pp_need_g >= 0 && M.pp_spool_g >= 0
                && M.pp_spool_g < M.pp_need_g);
    if (s_badge_l) {
        if (!has)      lbl_set(s_badge_l, LV_SYMBOL_WARNING " no spool");
        else if (low)  lbl_fmt(s_badge_l, LV_SYMBOL_WARNING " need %d g more",
                               M.pp_need_g - M.pp_spool_g);
        else           lbl_set(s_badge_l, LV_SYMBOL_OK " enough filament");
        deck_style_text_color(s_badge_l, (!has || low) ? C(bad) : C(good), 0);
    }
    if (s_badge)
        deck_style_border_color(s_badge, (!has || low) ? C(bad) : C(good), 0);
    if (s_count) lbl_fmt(s_count, "%d spools", M.nspool);
    spm_render();
}

static void build_spool(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_SPOOL] = pg;

    /* ---- aktif makara karti ---- */
    lv_obj_t *ac = mk_box(pg, 12, 12, 380, 250, false);
    Tk(ac, 12, 12, "ACTIVE SPOOL");
    s_chip = lv_obj_create(ac);
    lv_obj_set_size(s_chip, 18, 18);
    lv_obj_set_pos(s_chip, 12, 36);
    lv_obj_set_style_radius(s_chip, 4, 0);
    lv_obj_set_style_pad_all(s_chip, 0, 0);
    lv_obj_set_style_border_width(s_chip, 1, 0);
    deck_style_border_color(s_chip, C(line), 0);
    lv_obj_set_style_bg_opa(s_chip, LV_OPA_COVER, 0);
    deck_style_bg_color(s_chip, C(card2), 0);
    lv_obj_clear_flag(s_chip, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(s_chip, LV_OBJ_FLAG_CLICKABLE);

    s_name = T(ac, 40, 34, &lv_font_montserrat_16, C(ink), "");
    lv_label_set_long_mode(s_name, LV_LABEL_LONG_DOT);
    lv_obj_set_width(s_name, 328);
    s_vend = Tdim(ac, 12, 62, "");
    s_gram = T(ac, 12, 84, &lv_font_montserrat_28, C(accent), "-- g");
    s_pct_l = TR(ac, 12, 96, 356, &lv_font_montserrat_12, C(muted), "");
    s_bar   = mk_pbar(ac, 12, 126, 356, 8, C(accent));

    lv_obj_t *dv = lv_obj_create(ac);
    lv_obj_set_size(dv, 356, 1);
    lv_obj_set_pos(dv, 12, 148);
    deck_style_bg_color(dv, C(line), 0);
    lv_obj_set_style_bg_opa(dv, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dv, 0, 0);
    lv_obj_set_style_pad_all(dv, 0, 0);
    lv_obj_set_style_radius(dv, 0, 0);
    lv_obj_clear_flag(dv, LV_OBJ_FLAG_SCROLLABLE);

    Tk(ac, 12, 162, "This print needs");
    s_need_l = TR(ac, 12, 161, 356, &lv_font_montserrat_12, C(ink), "-- g");
    s_badge  = mk_box(ac, 12, 186, 356, 32, true);
    s_badge_l = T(s_badge, 10, 7, &lv_font_montserrat_14, C(good), "");
    Tdim(ac, 12, 226, "Grams come from Spoolman, need from the gcode.");

    mk_btn(pg, 12, 274, 182, 44, "CLEAR SPOOL", BK_DEF,
           &lv_font_montserrat_12, spm_clear_cb, NULL);
    mk_btn(pg, 210, 274, 182, 44, LV_SYMBOL_REFRESH " REFRESH", BK_DEF,
           &lv_font_montserrat_12, spm_reload_cb, NULL);

    /* ---- makara listesi ---- */
    lv_obj_t *lc = mk_box(pg, 404, 12, 384, 306, false);
    Tk(lc, 12, 12, "SPOOLMAN");
    s_count = TR(lc, 12, 12, 360, &lv_font_montserrat_12, C(dim), "");
    spm_list = lv_obj_create(lc);
    lv_obj_set_size(spm_list, 360, 254);
    lv_obj_set_pos(spm_list, 12, 40);
    lv_obj_set_style_bg_opa(spm_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(spm_list, 0, 0);
    lv_obj_set_style_pad_all(spm_list, 0, 0);
    lv_obj_set_style_pad_row(spm_list, 6, 0);
    lv_obj_set_flex_flow(spm_list, LV_FLEX_FLOW_COLUMN);

    Tdim(pg, 12, 334,
         "Tap a spool to make it active - Klipper gets SET_ACTIVE_SPOOL ID=n.");

    spool_refresh();
}
static void cb_spm_open(lv_event_t *e) { (void)e; show_page(PG_SPOOL); }

void ui_spools_begin(int n) {
    (void)n;
    M.nspool = 0;
    M.spool_loading = true;
    spm_render();
}
void ui_spools_add(int id, const char *name, int grams, uint32_t color) {
    if (M.nspool >= UI_SPOOL_MAX) return;
    int i = M.nspool++;
    M.spool_id[i] = id;
    strlcpy(M.spool_nm[i], name ? name : "?", sizeof(M.spool_nm[i]));
    M.spool_gr[i] = grams;
    M.spool_cl[i] = color;
}
void ui_spools_end(int active_id) {
    M.spool_act = active_id;
    M.spool_loading = false;
    /* aktif makarayi pre-print satirina yansit */
    for (int i = 0; i < M.nspool; i++) {
        if (M.spool_id[i] != active_id) continue;
        strlcpy(M.pp_spool, M.spool_nm[i], sizeof(M.pp_spool));
        M.pp_spool_g = M.spool_gr[i];
        M.pp_col     = M.spool_cl[i];
        break;
    }
    spool_refresh();
    pp_spool_refresh();
}

static void build_preprint(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_PREPRINT] = pg;

    lv_obj_t *hb = mk_box(pg, 12, 12, 776, 44, false);
    /* demo: accent cerceveli "START PRINT?" chip */
    lv_obj_t *hc = mk_btn(hb, 12, 9, 106, 26, "START PRINT?", BK_DEF,
                          &lv_font_montserrat_12, NULL, NULL);
    deck_style_border_color(hc, C(accent), 0);
    lv_obj_clear_flag(hc, LV_OBJ_FLAG_CLICKABLE);
    {
        lv_obj_t *hcl = lv_obj_get_child(hc, 0);
        if (hcl) deck_style_text_color(hcl, C(accent), 0);
    }
    lv_obj_t *nm = mk_label(hb, &lv_font_montserrat_14, C(ink),
                            M.pp_name[0] ? M.pp_name : "--");
    lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
    lv_obj_set_width(nm, 634);
    lv_obj_set_pos(nm, 120, 14);

    lv_obj_t *tb = mk_box(pg, 12, 68, 196, 196, false);
    lv_obj_t *tl = mk_label(tb, &lv_font_montserrat_12, C(dim),
                            "gcode thumbnail");
    lv_obj_align(tl, LV_ALIGN_CENTER, 0, -9);
    lv_obj_t *tl2 = mk_label(tb, &lv_font_montserrat_12, C(dim), "196 x 196");
    lv_obj_align(tl2, LV_ALIGN_CENTER, 0, 9);

    lv_obj_t *ib = mk_box(pg, 220, 68, 568, 196, false);
    static const char *pk[5] = { "Estimated time", "Filament", "Layers",
                                 "Temps", "Size / slicer" };
    for (int i = 0; i < 5; i++) {
        Tk(ib, 12, 16 + i * 34, pk[i]);
        const char *v = M.pp_v[i][0] ? M.pp_v[i] : "--";
        TR(ib, 12, (i == 0 ? 14 : 16) + i * 34, 530,
           i == 0 ? &lv_font_montserrat_16 : &lv_font_montserrat_12,
           i == 0 ? C(accent) : C(ink), v);
    }

    lv_obj_t *sb = mk_box(pg, 12, 276, 776, 44, false);
    lv_obj_t *chip = lv_obj_create(sb);
    lv_obj_set_size(chip, 18, 18);
    lv_obj_set_pos(chip, 12, 12);
    lv_obj_set_style_radius(chip, 4, 0);
    lv_obj_set_style_border_width(chip, 1, 0);
    deck_style_border_color(chip, C(line), 0);
    lv_obj_set_style_pad_all(chip, 0, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    deck_style_bg_color(chip, C(card2), 0);
    lv_obj_clear_flag(chip, LV_OBJ_FLAG_SCROLLABLE);
    pp_sw = chip;
    pp_spool_lbl = T(sb, 40, 13, &lv_font_montserrat_14, C(ink),
                     M.pp_spool[0] ? M.pp_spool : "Spool: unknown");
    pp_left_lbl = T(sb, 240, 15, &lv_font_montserrat_12, C(muted), "-- g left");
    lv_obj_t *spb = mk_pbar(sb, 330, 18, 60, 8, C(good));
    lv_bar_set_value(spb, M.pp_spool_left, LV_ANIM_OFF);
    pp_spool_bar = spb;
    pp_enough = mk_btn(sb, 410, 10, 92, 24, "enough", BK_DEF,
                       &lv_font_montserrat_12, NULL, NULL);
    lv_obj_clear_flag(pp_enough, LV_OBJ_FLAG_CLICKABLE);
    {
        lv_obj_t *el2 = lv_obj_get_child(pp_enough, 0);
        if (el2) deck_style_text_color(el2, C(good), 0);
    }
    pp_mod_lbl = TR(sb, 520, 14, 200, &lv_font_montserrat_12, C(muted), "");
    /* makara satirina dokunmak Spoolman secicisini acar */
    mk_btn(sb, 726, 10, 38, 24, LV_SYMBOL_LIST, BK_DEF,
           &lv_font_montserrat_12, cb_spm_open, NULL);
    pp_spool_refresh();

    mk_btn(pg,  12, 332, 176, 42, LV_SYMBOL_CLOSE " Cancel", BK_DEF,
           &lv_font_montserrat_14, cb_goto_files, NULL);
    mk_btn(pg, 200, 332, 196, 42, "Preheat only", BK_DEF,
           &lv_font_montserrat_14, cb_pp_preheat, NULL);
    mk_btn(pg, 408, 332, 380, 42, LV_SYMBOL_PLAY " START PRINT", BK_PRI,
           &lv_font_montserrat_16, cb_pp_start, NULL);
}

/* ============================ SAYFA: QUEUE ============================
 * demo PAGES.queue — Moonraker is kuyrugu                                */
static void cb_q_move(lv_event_t *e) {
    int v = (int)(intptr_t)lv_event_get_user_data(e);
    char r[24];
    snprintf(r, sizeof(r), "q_mv:%d:%d", v >> 1, (v & 1) ? 1 : -1);
    deck_request(r);
    deck_request("queue");
}
static void cb_q_del(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    char r[24];
    snprintf(r, sizeof(r), "q_del:%d", i);
    deck_request(r);
    deck_request("queue");
    ui_toast("Removed from queue");
}
static void cb_q_toggle(lv_event_t *e) {
    (void)e;
    deck_request(M.q_paused ? "q_start" : "q_pause");
    M.q_paused = !M.q_paused;
    deck_request("queue");
    queue_render();
}

static void queue_render(void) {
    if (q_state_lbl) {
        char sb[20];
        snprintf(sb, sizeof(sb), "%s %s", LV_SYMBOL_STOP,
                 M.q_paused ? "paused" : "running");
        lbl_set(q_state_lbl, sb);
        deck_style_text_color(q_state_lbl,
                                    M.q_paused ? C(muted) : C(good), 0);
        lv_obj_t *ch = lv_obj_get_parent(q_state_lbl);
        if (ch) deck_style_border_color(ch,
                                              M.q_paused ? C(line) : C(good), 0);
    }
    if (q_pause_lbl)
        lbl_set(q_pause_lbl, M.q_paused ? LV_SYMBOL_PLAY " Resume"
                                        : LV_SYMBOL_PAUSE " Pause queue");
    if (q_sum_lbl)
        lbl_set(q_sum_lbl, M.q_sum[0] ? M.q_sum : "no jobs");

    /* --- "printing now" karti (demo: box 12,68,776,64 accent cerceve) --- */
    if (q_cur_box) {
        int live = (M.printing || M.paused) && M.fname[0];
        if (live) {
            lv_obj_clear_flag(q_cur_box, LV_OBJ_FLAG_HIDDEN);
            if (q_cur_name) lbl_set(q_cur_name, M.fname);
            if (q_cur_hint) {
                char hb[96];
                snprintf(hb, sizeof(hb), "printing now - layer %d / %d - %s left",
                         M.layer_c, M.layer_m, M.tleft[0] ? M.tleft : "--");
                lbl_set(q_cur_hint, hb);
            }
            if (q_cur_bar) lv_bar_set_value(q_cur_bar, M.prog, LV_ANIM_OFF);
            if (q_cur_pct) lbl_fmt(q_cur_pct, "%d%%", M.prog);
        } else {
            lv_obj_add_flag(q_cur_box, LV_OBJ_FLAG_HIDDEN);
        }
    }

    if (!q_list) return;
    lv_obj_clean(q_list);

    if (M.q_n == 0) {
        lv_obj_t *l = mk_label(q_list, &lv_font_montserrat_14, C(muted),
                               M.q_loading ? "Loading queue..."
                                           : "Queue is empty");
        lv_obj_set_pos(l, 12, 20);
        return;
    }
    for (int i = 0; i < M.q_n && i < MAX_QUEUE; i++) {
        lv_obj_t *r = mk_box(q_list, 0, i * 66, 776, 58, false);

        char ib[6];
        snprintf(ib, sizeof(ib), "%d", i + 1);
        T(r, 10, 20, &lv_font_montserrat_12, C(muted), ib);

        lv_obj_t *th = mk_box(r, 34, 10, 38, 38, true);
        lv_obj_t *tl = mk_label(th, &lv_font_montserrat_12, C(dim), "img");
        lv_obj_center(tl);

        lv_obj_t *nm = mk_label(r, &lv_font_montserrat_14, C(ink), M.q_name[i]);
        lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
        lv_obj_set_width(nm, 508);
        lv_obj_set_pos(nm, 82, 10);
        Tdim(r, 82, 32, M.q_meta[i][0] ? M.q_meta[i] : "queued");

        mk_btn(r, 602, 10, 48, 38, LV_SYMBOL_UP, BK_DEF,
               &lv_font_montserrat_14, cb_q_move,
               (void *)(intptr_t)((i << 1) | 0));
        mk_btn(r, 660, 10, 48, 38, LV_SYMBOL_DOWN, BK_DEF,
               &lv_font_montserrat_14, cb_q_move,
               (void *)(intptr_t)((i << 1) | 1));
        lv_obj_t *db = mk_btn(r, 718, 10, 48, 38, LV_SYMBOL_CLOSE, BK_DEF,
                              &lv_font_montserrat_14, cb_q_del,
                              (void *)(intptr_t)i);
        {
            lv_obj_t *dl = lv_obj_get_child(db, 0);
            if (dl) deck_style_text_color(dl, C(accent), 0);
        }
    }
}

static void build_queue(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_QUEUE] = pg;

    lv_obj_t *hb = mk_box(pg, 12, 12, 360, 44, false);
    T(hb, 12, 14, &lv_font_montserrat_14, C(ink), "Print queue");
    /* demo: cerceveli durum chip'i */
    lv_obj_t *qc = mk_btn(hb, 98, 10, 84, 24, LV_SYMBOL_STOP " running",
                          BK_DEF, &lv_font_montserrat_12, NULL, NULL);
    lv_obj_clear_flag(qc, LV_OBJ_FLAG_CLICKABLE);
    q_state_lbl = lv_obj_get_child(qc, 0);

    lv_obj_t *sb = mk_box(pg, 384, 12, 268, 44, false);
    q_sum_lbl = mk_label(sb, &lv_font_montserrat_12, C(muted), "no jobs");
    lv_obj_set_pos(q_sum_lbl, 12, 16);

    lv_obj_t *qb = mk_btn(pg, 664, 12, 124, 44, LV_SYMBOL_PAUSE " Pause queue",
                          BK_DEF, &lv_font_montserrat_12, cb_q_toggle, NULL);
    q_pause_lbl = lv_obj_get_child(qb, 0);

    /* --------- calisan is karti (demo: box 12,68,776,64 accent) --------- */
    q_cur_box = mk_box(pg, 12, 68, 776, 64, false);
    deck_style_border_color(q_cur_box, C(accent), 0);
    lv_obj_t *cth = mk_box(q_cur_box, 10, 11, 42, 42, true);
    lv_obj_t *ctl = mk_label(cth, &lv_font_montserrat_12, C(dim), "img");
    lv_obj_center(ctl);
    q_cur_name = mk_label(q_cur_box, &lv_font_montserrat_14, C(accent), "--");
    lv_label_set_long_mode(q_cur_name, LV_LABEL_LONG_DOT);
    lv_obj_set_width(q_cur_name, 440);
    lv_obj_set_pos(q_cur_name, 62, 13);
    q_cur_hint = Tdim(q_cur_box, 62, 35, "printing now");
    q_cur_bar  = mk_pbar(q_cur_box, 514, 28, 200, 8, C(accent));
    q_cur_pct  = TR(q_cur_box, 620, 24, 144, &lv_font_montserrat_14,
                    C(accent), "0%");

    q_list = lv_obj_create(pg);
    lv_obj_set_size(q_list, 776, 200);
    lv_obj_set_pos(q_list, 12, 144);
    lv_obj_set_style_bg_opa(q_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(q_list, 0, 0);
    lv_obj_set_style_pad_all(q_list, 0, 0);
    lv_obj_set_scroll_dir(q_list, LV_DIR_VER);

    Tdim(pg, 12, 348,
         "Queue lives in Moonraker - it keeps running with the screen off.");
    queue_render();
}

/* ============================ SAYFA: CONSOLE ============================ */
static void console_widget_append(int kind, const char *text) {
    if (!con_log) return;
    lv_color_t c = C(muted);
    if (kind == UI_CON_CMD)  c = C(ink);     /* demo: "> ..." satiri ink */
    if (kind == UI_CON_INFO) c = C(muted);
    if (kind == UI_CON_ERR)  c = C(bad);
    lv_obj_t *l = mk_label(con_log, &lv_font_montserrat_12, c, text);
    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_width(l, 752);
    while (lv_obj_get_child_count(con_log) > CON_MAX)
        lv_obj_del(lv_obj_get_child(con_log, 0));
    lv_obj_scroll_to_y(con_log, LV_COORD_MAX, LV_ANIM_OFF);
}
void ui_console_line(int kind, const char *text) {
    /* gecmis halkasina yaz (sayfa kapaliyken de birikir) */
    int idx = (con_hhead + con_hn) % CON_KEEP;
    if (con_hn == CON_KEEP) { idx = con_hhead; con_hhead = (con_hhead + 1) % CON_KEEP; }
    else con_hn++;
    strlcpy(con_hist[idx], text, sizeof(con_hist[0]));
    con_hkind[idx] = (uint8_t)kind;
    console_widget_append(kind, text);
}

static void con_send(void) {
    const char *t = lv_textarea_get_text(con_ta);
    if (!t || !t[0]) return;
    char b[92];
    snprintf(b, sizeof(b), "> %s", t);
    ui_console_line(UI_CON_CMD, b);
    deck_gcode(t);
    lv_textarea_set_text(con_ta, "");
}
/* klavye acikken textarea'yi klavyenin USTUNE tasi (yazileni gorebil) */
#define CON_TA_Y_NORMAL 318
#define CON_TA_Y_KB     150
static void con_kb_hide(void) {
    if (con_kb) lv_obj_add_flag(con_kb, LV_OBJ_FLAG_HIDDEN);
    if (con_ta) lv_obj_set_y(con_ta, CON_TA_Y_NORMAL);
    if (con_send_b) lv_obj_set_y(con_send_b, CON_TA_Y_NORMAL);
}
static void cb_con_send(lv_event_t *e) { (void)e; con_send(); }
static void cb_con_kb_ready(lv_event_t *e) {
    (void)e;
    con_send();
    con_kb_hide();
}
static void cb_con_kb_cancel(lv_event_t *e) {
    (void)e;
    con_kb_hide();
}
static void cb_con_ta_focus(lv_event_t *e) {
    (void)e;
    lv_obj_clear_flag(con_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(con_kb);
    if (con_ta) lv_obj_set_y(con_ta, CON_TA_Y_KB);
    if (con_send_b) lv_obj_set_y(con_send_b, CON_TA_Y_KB);
}
static void cb_con_clear(lv_event_t *e) {
    (void)e;
    con_hn = 0;
    con_hhead = 0;
    if (con_log) lv_obj_clean(con_log);
    ui_console_line(UI_CON_INFO, "Console cleared.");
}
static void cb_con_chip(lv_event_t *e) {
    const char *g = (const char *)lv_event_get_user_data(e);
    char b[64];
    snprintf(b, sizeof(b), "> %s", g);
    ui_console_line(UI_CON_CMD, b);
    deck_gcode(g);
}
static void build_console(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_CON] = pg;

    /* ---------------- log kutusu ---------------- */
    lv_obj_t *lb = mk_box(pg, 12, 12, 776, 240, false);
    Tk(lb, 12, 10, "CONSOLE");
    mk_btn(lb, 668, 8, 96, 32, LV_SYMBOL_TRASH " Clear", BK_DEF,
           &lv_font_montserrat_12, cb_con_clear, NULL);

    con_log = lv_obj_create(lb);
    lv_obj_set_size(con_log, 752, 186);
    lv_obj_set_pos(con_log, 12, 44);
    lv_obj_set_style_bg_opa(con_log, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(con_log, 0, 0);
    lv_obj_set_style_pad_all(con_log, 0, 0);
    lv_obj_set_style_pad_row(con_log, 4, 0);
    lv_obj_set_flex_flow(con_log, LV_FLEX_FLOW_COLUMN);
    if (con_hn == 0) {
        ui_console_line(UI_CON_INFO, "Console ready.");
    } else {
        for (int i = 0; i < con_hn; i++) {
            int idx = (con_hhead + i) % CON_KEEP;
            console_widget_append(con_hkind[idx], con_hist[idx]);
        }
    }

    /* ---------------- hizli komutlar ---------------- */
    static const char *chips[5] = { "G28", "M114", "QUERY_ENDSTOPS",
                                    "FIRMWARE_RESTART", "M112" };
    for (int i = 0; i < 5; i++)
        mk_btn(pg, 12 + i * 156, 264, 148, 40, chips[i],
               BK_DEF, &lv_font_montserrat_12, cb_con_chip,
               (void *)chips[i]);

    /* ---------------- giris satiri ---------------- */
    con_ta = lv_textarea_create(pg);
    lv_textarea_set_one_line(con_ta, true);
    lv_textarea_set_placeholder_text(con_ta, "Type a gcode command...");
    lv_obj_set_size(con_ta, 660, 44);
    lv_obj_set_pos(con_ta, 12, CON_TA_Y_NORMAL);
    deck_style_bg_color(con_ta, C(card), 0);
    lv_obj_set_style_bg_opa(con_ta, LV_OPA_COVER, 0);
    deck_style_border_color(con_ta, C(line), 0);
    lv_obj_set_style_border_width(con_ta, 1, 0);
    lv_obj_set_style_radius(con_ta, 10, 0);
    deck_style_text_color(con_ta, C(ink), 0);
    lv_obj_set_style_text_font(con_ta, &lv_font_montserrat_12, 0);
    lv_obj_add_event_cb(con_ta, cb_con_ta_focus, LV_EVENT_CLICKED, NULL);

    con_send_b = mk_btn(pg, 684, CON_TA_Y_NORMAL, 104, 44, LV_SYMBOL_RIGHT
                        " SEND", BK_PRI, &lv_font_montserrat_14, cb_con_send,
                        NULL);

    /* ---------------- QWERTY klavye (layer_top; gizli baslar) ---------- */
    con_kb = lv_keyboard_create(lv_layer_top());
    lv_keyboard_set_textarea(con_kb, con_ta);
    lv_keyboard_set_mode(con_kb, LV_KEYBOARD_MODE_TEXT_UPPER);
    lv_obj_set_size(con_kb, 800, 220);
    lv_obj_align(con_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    deck_style_bg_color(con_kb, C(field), LV_PART_MAIN);
    deck_style_bg_color(con_kb, C(card2), LV_PART_ITEMS);
    deck_style_border_color(con_kb, C(line), LV_PART_ITEMS);
    lv_obj_set_style_border_width(con_kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_radius(con_kb, 8, LV_PART_ITEMS);
    deck_style_text_color(con_kb, C(ink), LV_PART_ITEMS);
    deck_style_bg_color(con_kb, C(chip),
                              LV_PART_ITEMS | LV_STATE_PRESSED);
    lv_obj_add_flag(con_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(con_kb, cb_con_kb_ready, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(con_kb, cb_con_kb_cancel, LV_EVENT_CANCEL, NULL);
}

/* ============================ SAYFA: SETTINGS ============================ */
static void cb_br_slider(lv_event_t *e) {
    lv_obj_t *s = (lv_obj_t *)lv_event_get_target(e);
    int v = (int)lv_slider_get_value(s);
    if (v < 5) v = 5;
    M.bright = v;
    lbl_fmt(s_br_lb, "%d%%", v);
    deck_brightness(v);
}
static void cb_dd_off(lv_event_t *e) {
    lv_obj_t *d = (lv_obj_t *)lv_event_get_target(e);
    M.scroff_idx = dd_get_selected(d);
    deck_screen_off_idx(M.scroff_idx);
}
static void cb_dd_slp(lv_event_t *e) {
    lv_obj_t *d = (lv_obj_t *)lv_event_get_target(e);
    M.dsleep_idx = dd_get_selected(d);
    deck_deep_sleep_idx(M.dsleep_idx);
}
static void cb_dd_conn(lv_event_t *e) {
    lv_obj_t *d = (lv_obj_t *)lv_event_get_target(e);
    M.conn_mode = (int)dd_get_selected(d);
    deck_conn(M.conn_mode);
    ui_toast(M.conn_mode ? "WiFi mode saved - restart screen to switch"
                         : "ESP-NOW mode saved - restart screen to switch");
}
static void cb_goto_wifi(lv_event_t *e) { (void)e; show_page(PG_WIFI); }
static void cb_dd_sav(lv_event_t *e) {
    lv_obj_t *d = (lv_obj_t *)lv_event_get_target(e);
    M.saver_on = (int)dd_get_selected(d);
    deck_saver(M.saver_on);
    ui_toast(M.saver_on ? "Screen saver on" : "Screen saver off");
}
static void ui_rebuild(void);
/* Tema degisimi: dropdown kendi event'i icindeyken UI'yi yikmak guvensiz.
 * Rebuild'i tek atimlik timer'a ertele. */
static void rebuild_timer_cb(lv_timer_t *t) {
    (void)t;
    ui_rebuild();
}
static void cb_dd_th(lv_event_t *e) {
    lv_obj_t *d = (lv_obj_t *)lv_event_get_target(e);
    int th = (int)dd_get_selected(d);
    if (th == M.theme) return;
    M.theme = th;
    deck_theme(th);
    lv_timer_t *t = lv_timer_create(rebuild_timer_cb, 30, NULL);
    lv_timer_set_repeat_count(t, 1);
}
/* ===================== DEMO TARZI MODAL DROPDOWN =====================
 * Yerli lv_dropdown yerine: alan + ekran ortasinda liste modali.
 * cb, alan nesnesi hedefiyle LV_EVENT_VALUE_CHANGED olarak cagrilir;
 * secili indeks dd_get_selected() ile okunur.                        */
#define DD_MAX 6
typedef struct {
    lv_obj_t     *field;
    lv_obj_t     *lbl;
    const char   *opts;     /* '\n' ayrilmis, static omurlu */
    const char   *title;
    uint16_t      sel;
    lv_event_cb_t cb;
} dd_t;
static dd_t      DDR[DD_MAX];
static int       dd_n   = 0;
static lv_obj_t *ov_dd  = NULL;
static int       dd_cur = -1;

static int dd_count(const char *o) {
    if (!o || !o[0]) return 0;
    int n = 1;
    for (const char *p = o; *p; p++) if (*p == '\n') n++;
    return n;
}
static void dd_opt_at(const char *o, int idx, char *out, size_t n) {
    out[0] = '\0';
    if (!o) return;
    const char *p = o;
    for (int i = 0; i < idx && p; i++) {
        p = strchr(p, '\n');
        if (p) p++;
    }
    if (!p) return;
    const char *e = strchr(p, '\n');
    size_t len = e ? (size_t)(e - p) : strlen(p);
    if (len >= n) len = n - 1;
    memcpy(out, p, len);
    out[len] = '\0';
}
static int dd_find(lv_obj_t *f) {
    for (int i = 0; i < dd_n; i++) if (DDR[i].field == f) return i;
    return -1;
}
static uint16_t dd_get_selected(lv_obj_t *f) {
    int i = dd_find(f);
    return (i < 0) ? 0 : DDR[i].sel;
}
static void dd_sync_label(int i) {
    char b[40];
    dd_opt_at(DDR[i].opts, DDR[i].sel, b, sizeof(b));
    if (DDR[i].lbl) lbl_set(DDR[i].lbl, b);
}
static void dd_modal_close(void) {
    if (ov_dd) {
        /* olay callback'i icinden cagrilabiliyor -> senkron silme guvensiz */
        lv_obj_add_flag(ov_dd, LV_OBJ_FLAG_HIDDEN);
        lv_obj_del_async(ov_dd);
        ov_dd = NULL;
    }
    dd_cur = -1;
}
static void dd_close_cb(lv_event_t *e) { (void)e; dd_modal_close(); }
static void dd_pick_cb(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    int i = dd_cur;
    dd_modal_close();
    if (i < 0 || i >= dd_n) return;
    if (DDR[i].sel == (uint16_t)idx) return;
    DDR[i].sel = (uint16_t)idx;
    dd_sync_label(i);
    if (DDR[i].cb) {
        /* cb icinde tema rebuild'i olabilir -> modal zaten kapali */
        lv_obj_send_event(DDR[i].field, LV_EVENT_VALUE_CHANGED, NULL);
    }
}
static void dd_open_cb(lv_event_t *e) {
    lv_obj_t *f = (lv_obj_t *)lv_event_get_user_data(e);
    int i = dd_find(f);
    if (i < 0) return;
    dd_modal_close();
    dd_cur = i;

    int n = dd_count(DDR[i].opts);
    int h = 58 + n * 38;
    if (h > 330) h = 330;
    int y = (386 - h) / 2;
    if (y < 46) y = 46;

    ov_dd = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_dd, 800, 480);
    lv_obj_set_pos(ov_dd, 0, 0);
    deck_style_bg_color(ov_dd, lv_color_hex(0x0a0a0c), 0);
    lv_obj_set_style_bg_opa(ov_dd, 216, 0);
    lv_obj_set_style_border_width(ov_dd, 0, 0);
    lv_obj_set_style_radius(ov_dd, 0, 0);
    lv_obj_set_style_pad_all(ov_dd, 0, 0);
    lv_obj_clear_flag(ov_dd, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(ov_dd, dd_close_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *cd = lv_obj_create(ov_dd);
    lv_obj_set_size(cd, 300, h);
    lv_obj_set_pos(cd, 250, y);
    deck_style_bg_color(cd, C(card), 0);
    lv_obj_set_style_bg_opa(cd, LV_OPA_COVER, 0);
    deck_style_border_color(cd, C(line), 0);
    lv_obj_set_style_border_width(cd, 1, 0);
    lv_obj_set_style_radius(cd, 10, 0);
    lv_obj_set_style_pad_all(cd, 0, 0);
    lv_obj_clear_flag(cd, LV_OBJ_FLAG_SCROLLABLE);

    T(cd, 12, 12, &lv_font_montserrat_14, C(ink),
      DDR[i].title ? DDR[i].title : "Select");
    lv_obj_t *xb = mk_btn(cd, 248, 4, 48, 38, LV_SYMBOL_CLOSE, BK_GHOST,
                          &lv_font_montserrat_16, dd_close_cb, NULL);
    lv_obj_set_style_border_width(xb, 0, 0);
    lv_obj_set_style_bg_opa(xb, LV_OPA_TRANSP, 0);

    lv_obj_t *ls = lv_obj_create(cd);
    lv_obj_set_size(ls, 276, h - 46);
    lv_obj_set_pos(ls, 12, 40);
    lv_obj_set_style_bg_opa(ls, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ls, 0, 0);
    lv_obj_set_style_pad_all(ls, 0, 0);
    lv_obj_set_style_pad_row(ls, 6, 0);
    lv_obj_set_scroll_dir(ls, LV_DIR_VER);
    lv_obj_set_flex_flow(ls, LV_FLEX_FLOW_COLUMN);

    for (int k = 0; k < n; k++) {
        char ob[40], rb[46];
        dd_opt_at(DDR[i].opts, k, ob, sizeof(ob));
        int on = (k == (int)DDR[i].sel);
        snprintf(rb, sizeof(rb), "%s%s", on ? LV_SYMBOL_OK "  " : "    ", ob);
        lv_obj_t *b = mk_btn(ls, 0, 0, 276, 32, rb, on ? BK_ON : BK_DEF,
                             &lv_font_montserrat_12, dd_pick_cb,
                             (void *)(intptr_t)k);
        lv_obj_t *bl = lv_obj_get_child(b, 0);
        if (bl) lv_obj_align(bl, LV_ALIGN_LEFT_MID, 12, 0);
    }
}

static lv_obj_t *mk_dd_t(lv_obj_t *par, const char *title, const char *opts,
                         uint16_t sel, lv_event_cb_t cb) {
    lv_obj_t *f = lv_button_create(par);
    lv_obj_add_style(f, &ST_FIELD, 0);
    lv_obj_set_style_shadow_width(f, 0, 0);
    lv_obj_t *l = mk_label(f, &lv_font_montserrat_12, C(ink), "");
    lv_obj_align(l, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_t *ar = mk_label(f, &lv_font_montserrat_12, C(muted), LV_SYMBOL_DOWN);
    lv_obj_align(ar, LV_ALIGN_RIGHT_MID, 0, 0);

    if (dd_n < DD_MAX) {
        DDR[dd_n].field = f;
        DDR[dd_n].lbl   = l;
        DDR[dd_n].opts  = opts;
        DDR[dd_n].title = title;
        DDR[dd_n].sel   = sel;
        DDR[dd_n].cb    = cb;
        dd_sync_label(dd_n);
        dd_n++;
    }
    if (cb) lv_obj_add_event_cb(f, cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_add_event_cb(f, dd_open_cb, LV_EVENT_CLICKED, f);
    return f;
}
static void cb_tg_sav(lv_event_t *e) {
    lv_obj_t *sw = (lv_obj_t *)lv_event_get_target(e);
    M.saver_on = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1 : 0;
    deck_saver(M.saver_on);
    ui_toast(M.saver_on ? "Screensaver clock on" : "Screensaver clock off");
}
static void cb_tg_invz(lv_event_t *e) {
    lv_obj_t *sw = (lv_obj_t *)lv_event_get_target(e);
    M.invz = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1 : 0;
    deck_invz(M.invz);
    bs_render();
    ui_toast(M.invz ? "Invert Z on: bed moves" : "Invert Z off: nozzle moves");
}
static void cb_tg_lock(lv_event_t *e) {
    lv_obj_t *sw = (lv_obj_t *)lv_event_get_target(e);
    M.lock_on = lv_obj_has_state(sw, LV_STATE_CHECKED) ? 1 : 0;
    deck_lock(M.lock_on);
    sv_lock_apply();          /* kilit ekranini hemen guncelle (eskiden no-op'ti) */
    ui_toast(M.lock_on ? "Slide to unlock on" : "Slide to unlock off");
}
static void conn_apply(void) {
    for (int i = 0; i < 2; i++) {
        if (!s_conn_b[i]) continue;
        bool on = (M.conn_mode == i);
        deck_style_bg_color(s_conn_b[i], on ? C(sel) : C(card2), 0);
        deck_style_border_color(s_conn_b[i], on ? C(accent) : C(line), 0);
    }
    if (s_wifi_b) {
        bool en = (M.conn_mode == 1);
        /* style_opa yerine parca opakligi — layer tahsisi yapmaz */
        lv_obj_set_style_bg_opa(s_wifi_b, en ? LV_OPA_COVER : LV_OPA_30, 0);
        lv_obj_set_style_border_opa(s_wifi_b, en ? LV_OPA_COVER : LV_OPA_30, 0);
        lv_obj_set_style_text_opa(s_wifi_b, en ? LV_OPA_COVER : LV_OPA_40, 0);
        if (en) lv_obj_add_flag(s_wifi_b, LV_OBJ_FLAG_CLICKABLE);
        else    lv_obj_clear_flag(s_wifi_b, LV_OBJ_FLAG_CLICKABLE);
    }
}
static void cb_conn_sel(lv_event_t *e) {
    int v = (int)(intptr_t)lv_event_get_user_data(e);
    if (v == M.conn_mode) return;
    M.conn_mode = v;
    deck_conn(v);
    conn_apply();
    ui_toast(v ? "WiFi mode saved - restart screen to switch"
               : "ESP-NOW mode saved - restart screen to switch");
}
static void cb_goto_health(lv_event_t *e) { (void)e; show_page(PG_HEALTH); }
static void cb_goto_hub(lv_event_t *e)    { (void)e; deck_request("calibrate"); }

static void build_settings(void) {
    dd_n = 0;                  /* sayfa yeniden kuruluyor: kayitlar tazelenir */
    dd_modal_close();
    lv_obj_t *pg = mk_page();
    pages[PG_SET] = pg;

    /* ---------------- sol kart ---------------- */
    lv_obj_t *card = mk_box(pg, 12, 12, 382, 362, false);

    Tk(card, 12, 14, "Brightness");
    s_br_lb = TR(card, 12, 12, 358, &lv_font_montserrat_14, C(ink), "80%");
    s_br_sl = mk_slim(card, 12, 36, 358, true, cb_br_slider, NULL);
    lv_slider_set_range(s_br_sl, 5, 100);
    lv_slider_set_value(s_br_sl, M.bright, LV_ANIM_OFF);
    lbl_fmt(s_br_lb, "%d%%", M.bright);

    Tk(card, 12, 70, "Screen off");
    s_dd_off = mk_dd_t(card, "Screen off after",
                       "never\n30 seconds\n1 minute\n2 minutes\n5 minutes\n"
                       "10 minutes",
                       M.scroff_idx, cb_dd_off);
    lv_obj_set_size(s_dd_off, 150, 30);
    lv_obj_set_pos(s_dd_off, 220, 64);

    Tk(card, 12, 108, "Deep sleep unavailable on RGB displays");
    Tk(card, 12, 146, "Theme");
    s_dd_th = mk_dd_t(card, "Theme", THEME_NAMES, (uint16_t)M.theme, cb_dd_th);
    lv_obj_set_size(s_dd_th, 150, 30);
    lv_obj_set_pos(s_dd_th, 220, 140);

    /* two toggles share a row so Invert Z fits without shrinking anything */
    Tk(card, 12, 182, "Screensaver");
    s_tg_sav = mk_toggle(card, 136, 178, M.saver_on != 0, cb_tg_sav, NULL);
    Tk(card, 206, 182, "Slide lock");
    s_tg_lock = mk_toggle(card, 326, 178, M.lock_on != 0, cb_tg_lock, NULL);

    /* Voyager: "Invert Z jog buttons (bed moves in Z)" */
    Tk(card, 12, 218, "Invert Z (bed moves in Z)");
    s_tg_invz = mk_toggle(card, 326, 214, M.invz != 0, cb_tg_invz, NULL);

    Tk(card, 12, 252, "Connection: Wi-Fi / Moonraker");
    s_conn_b[0] = s_conn_b[1] = NULL;
    M.conn_mode = 1;
    {   /* demo: "WiFi settings - <ssid>" (ikonsuz, dinamik) */
        char wb[80];
        snprintf(wb, sizeof(wb), "WiFi settings - %s %s",
                 M.w_ssid[0] ? M.w_ssid : "not set", LV_SYMBOL_RIGHT);
        s_wifi_b = mk_btn(card, 12, 314, 358, 34, wb, BK_DEF,
                          &lv_font_montserrat_12, cb_goto_wifi, NULL);
    }
    conn_apply();

    /* ---------------- sag sutun: 8 aksiyon ---------------- */
    /* demo sirasi: FW / Klipper / Z Cal / PID / Shutdown / Restart /
     * Z Offset (babystep modal) / Bed Mesh — hepsi duz buton, ikon yok */
    struct { const char *tx; int kind; lv_event_cb_t cb; } bt[8] = {
        { "Firmware Restart", BK_DEF, cb_fwre   },
        { "Klipper Restart",  BK_DEF, cb_kres   },
        { "Z Calibrate",      BK_DEF, cb_zcal   },
        { "PID Tune",         BK_DEF, cb_pid    },
        { "Shutdown Pi",      BK_DEF, cb_shut   },
        { "Restart Pi",       BK_DEF, cb_reboot },
        { "Z Offset",         BK_DEF, bs_open_cb },
        { "Bed Mesh",         BK_DEF, cb_mesh   },
    };
    for (int i = 0; i < 8; i++)
        mk_btn(pg, 406 + (i % 2) * 196, 12 + (i / 2) * 62, 186, 52,
               bt[i].tx, bt[i].kind, &lv_font_montserrat_12, bt[i].cb, NULL);

    mk_btn(pg, 406, 260, 382, 46, "SYSTEM HEALTH", BK_DAN,
           &lv_font_montserrat_14, cb_goto_health, NULL);
    /* alt sira ikiye bolundu: LOCK | HUBS (187 + 8 + 187 = 382) */
    mk_btn(pg, 406, 316, 187, 46, LV_SYMBOL_EYE_CLOSE " LOCK",
           BK_DEF, &lv_font_montserrat_14, cb_lock, NULL);
    mk_btn(pg, 601, 316, 187, 46, LV_SYMBOL_SETTINGS " TOUCH",
           BK_DEF, &lv_font_montserrat_14, cb_goto_hub, NULL);
}

/* ========================= PI NETWORK MODALI =========================
 * Health sayfasindaki QR kutusuna dokununca acilir.
 *
 * AMAC: Pi'nin WiFi'si dustugunde (wlan0 kopmasi) ekrandan tek tusla geri
 * getirmek. Sifre GIRILMEZ, tarama YAPILMAZ — Pi'de zaten KAYITLI olan
 * baglantiyi yeniden ayaga kaldiririz. Boylece ESP-NOW uzerinden duz metin
 * sifre gecmez.
 *
 * Zincir:  ekran -> hub -> Klipper makrosu -> wifi_agent.sh -> nmcli
 *          sonuc -> EB_SET KEY=net.* -> hub -> ekran
 *
 * Kullanilan anahtarlar (hepsi 31 karakter siniri icinde):
 *   net.st    "up" | "down" | "busy"
 *   net.ssid  bagli oldugu ag adi
 *   net.ip    wlan0 IPv4
 *   net.sig   sinyal yuzdesi (sadece rakam)
 *
 * NOT: Bu yol Klipper AYAKTAYKEN calisir. Klipper de olmusse ekrandan
 * yapilacak bir sey yok — kabloyu takmak gerekir.                       */
static void pinet_render(void) {
    if (!ov_pinet) return;
    uint32_t now = lv_tick_get();
    /* komut gonderdik ama henuz cevap gelmediyse "busy" gorunumu */
    bool waiting = M.net_sent && (now - M.net_sent < 20000) &&
                   (M.net_ts == 0 || (int32_t)(M.net_ts - M.net_sent) < 0);
    bool up   = (strcmp(M.net_st, "up") == 0);
    bool busy = waiting || (strcmp(M.net_st, "busy") == 0);

    lbl_set(pn_st, busy ? "working..." : (up ? "connected" :
            (M.net_st[0] ? "disconnected" : "unknown")));
    deck_style_text_color(pn_st, busy ? C(warn_tx) : (up ? C(good) : C(dim)), 0);
    if (pn_dot)
        deck_style_bg_color(pn_dot,
                                  busy ? C(warn_tx) : (up ? C(good) : C(dim)), 0);

    lbl_set(pn_ssid, M.net_ssid[0] ? M.net_ssid : "--");
    lbl_set(pn_ip,   M.net_ip[0]   ? M.net_ip   : "--");
    if (M.net_sig[0]) lbl_fmt(pn_sig, "%s%%", M.net_sig);
    else              lbl_set(pn_sig, "--");

    if (busy)
        lbl_set(pn_hint, "Command sent - waiting for the Pi...");
    else if (M.net_ts == 0)
        lbl_set(pn_hint, "No data yet. Tap REFRESH.");
    else
        lbl_set(pn_hint, "Reconnect uses the network saved on the Pi.");
}

static void pinet_send(const char *cmd) {
    M.net_sent = lv_tick_get();
    if (!M.net_sent) M.net_sent = 1;
    deck_gcode(cmd);
    pinet_render();
}
static void cb_pn_close(lv_event_t *e) {
    (void)e;
    if (ov_pinet) lv_obj_add_flag(ov_pinet, LV_OBJ_FLAG_HIDDEN);
}
static void cb_pn_refresh(lv_event_t *e) { (void)e; pinet_send("WIFI_STATUS"); }
static void cb_pn_recon(lv_event_t *e)   { (void)e; pinet_send("WIFI_RECONNECT"); }
static void cb_pn_restart(lv_event_t *e) { (void)e; pinet_send("WIFI_RESTART"); }

/* modal acikken durumu periyodik tazele (kapaliyken hicbir sey gonderilmez) */
static void pinet_tick_cb(lv_timer_t *t) {
    (void)t;
    if (!ov_pinet || lv_obj_has_flag(ov_pinet, LV_OBJ_FLAG_HIDDEN)) return;
    static uint8_t n = 0;
    pinet_render();
    if (++n >= 6) { n = 0; deck_gcode("WIFI_STATUS"); }
}

static void pn_row(lv_obj_t *c, int y, const char *key, lv_obj_t **out) {
    Tk(c, 20, y + 4, key);
    *out = T(c, 190, y, &lv_font_montserrat_16, C(ink), "--");
}

static void build_pinet(void) {
    ov_pinet = lv_obj_create(lv_layer_top());
    lv_obj_set_size(ov_pinet, 800, 480);
    lv_obj_set_pos(ov_pinet, 0, 0);
    deck_style_bg_color(ov_pinet, lv_color_hex(0x0a0a0c), 0);
    lv_obj_set_style_bg_opa(ov_pinet, 216, 0);
    lv_obj_set_style_border_width(ov_pinet, 0, 0);
    lv_obj_set_style_radius(ov_pinet, 0, 0);
    lv_obj_set_style_pad_all(ov_pinet, 0, 0);
    lv_obj_clear_flag(ov_pinet, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(ov_pinet, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(ov_pinet, cb_pn_close, LV_EVENT_CLICKED, NULL);

    lv_obj_t *c = mk_box(ov_pinet, 140, 87, 520, 306, false);
    lv_obj_set_style_radius(c, 16, 0);

    Tk(c, 20, 16, "PI NETWORK");
    Tdim(c, 20, 34, "Raspberry Pi wlan0 - not the screen's own WiFi");

    lv_obj_t *xb = lv_button_create(c);
    lv_obj_set_size(xb, 34, 30);
    lv_obj_set_pos(xb, 468, 12);
    lv_obj_add_style(xb, &ST_BTN, 0);
    lv_obj_add_style(xb, &ST_BTN_PR, LV_STATE_PRESSED);
    lv_obj_add_event_cb(xb, cb_pn_close, LV_EVENT_CLICKED, NULL);
    lv_obj_t *xl = mk_label(xb, &lv_font_montserrat_12, C(ink), LV_SYMBOL_CLOSE);
    lv_obj_center(xl);

    pn_row(c, 68,  "STATUS",     &pn_st);
    pn_row(c, 102, "NETWORK",    &pn_ssid);
    pn_row(c, 136, "IP ADDRESS", &pn_ip);
    pn_row(c, 170, "SIGNAL",     &pn_sig);

    /* durum noktasi — STATUS satirinin solunda */
    pn_dot = lv_obj_create(c);
    lv_obj_set_size(pn_dot, 10, 10);
    lv_obj_set_pos(pn_dot, 170, 76);
    lv_obj_set_style_radius(pn_dot, 5, 0);
    lv_obj_set_style_border_width(pn_dot, 0, 0);
    lv_obj_set_style_bg_opa(pn_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(pn_dot, 0, 0);
    lv_obj_clear_flag(pn_dot, LV_OBJ_FLAG_SCROLLABLE);

    pn_hint = Tdim(c, 20, 208, "");

    mk_btn(c,  16, 232, 150, 58, "REFRESH",      BK_DEF,
           &lv_font_montserrat_14, cb_pn_refresh, NULL);
    mk_btn(c, 176, 232, 170, 58, "RECONNECT",    BK_PRI,
           &lv_font_montserrat_14, cb_pn_recon, NULL);
    mk_btn(c, 356, 232, 148, 58, "WIFI RESTART", BK_DEF,
           &lv_font_montserrat_14, cb_pn_restart, NULL);

    pinet_render();
}

static void pinet_open(void) {
    if (!ov_pinet) return;
    lv_obj_clear_flag(ov_pinet, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(ov_pinet);
    pinet_render();
    deck_gcode("WIFI_STATUS");
}
static void cb_pn_open(lv_event_t *e) { (void)e; pinet_open(); }

/* ============================ SAYFA: HEALTH ============================
 * demo PAGES.health — Pi / Klipper / link kartlari + telefon karesi      */
static void health_render(void) {
    static const char *dash = "--";
    /* ekranin kendi bildigi satirlar: RSSI + LVGL havuzu + firmware */
    if (M.rssi_valid)
        snprintf(M.hz_ln[0], sizeof(M.hz_ln[0]), "%d dBm", M.rssi_dbm);
    {
        lv_mem_monitor_t mon;
        lv_mem_monitor(&mon);
        snprintf(M.hz_ln[4], sizeof(M.hz_ln[4]), "%d%% used",
                 (int)mon.used_pct);
    }
    if (!M.hz_ln[5][0])
        strlcpy(M.hz_ln[5], "deck " UI_DECK_VER, sizeof(M.hz_ln[5]));
    for (int i = 0; i < 5; i++) {
        if (hz_lbl_pi[i]) lbl_set(hz_lbl_pi[i],
                                  M.hz_pi[i][0] ? M.hz_pi[i] : dash);
        if (hz_lbl_kl[i]) lbl_set(hz_lbl_kl[i],
                                  M.hz_kl[i][0] ? M.hz_kl[i] : dash);
    }
    for (int i = 0; i < 6; i++)
        if (hz_lbl_ln[i]) lbl_set(hz_lbl_ln[i],
                                  M.hz_ln[i][0] ? M.hz_ln[i] : dash);
    if (hz_lbl_host)
        lbl_set(hz_lbl_host, M.hz_host[0] ? M.hz_host : "mainsail.local");
    /* OPEN ON PHONE satirindaki IP: Pi'nin GERCEK wlan0 adresi (net.ip),
     * kullanicinin WIFI sayfasinda elle girdigi MOONRAKER IP degil. Ikisi
     * karisirsa burada bayat/varsayilan bir adres (192.168.1.1) gorunur ama
     * PI NETWORK modali dogruyu gosterir - tam olarak bu hata bildirildi.
     * net.* henuz gelmediyse (wifi_agent kurulmamis olabilir) elle girilen
     * adrese dusuyoruz; o da yoksa yalan soylemek yerine bos birakiyoruz. */
    if (hz_lbl_ip) lbl_set(hz_lbl_ip, M.net_ip[0] ? M.net_ip
                                    : (M.w_ip[0] ? M.w_ip : "no IP yet"));

    /* demo: saglikli degerler yesil */
    if (hz_lbl_pi[4] && strstr(M.hz_pi[4], "no"))
        deck_style_text_color(hz_lbl_pi[4], C(good), 0);
    if (hz_lbl_kl[0] && strstr(M.hz_kl[0], "ready"))
        deck_style_text_color(hz_lbl_kl[0], C(good), 0);
    if (hz_lbl_kl[3] && strcmp(M.hz_kl[3], "0") == 0)
        deck_style_text_color(hz_lbl_kl[3], C(good), 0);
    if (hz_lbl_ln[0] && M.rssi_valid && M.rssi_dbm > -70)
        deck_style_text_color(hz_lbl_ln[0], C(good), 0);
}

static void health_card(lv_obj_t *pg, int x, int y, int w, int h,
                        const char *title, const char **keys, int n,
                        lv_obj_t **out) {
    lv_obj_t *c = mk_box(pg, x, y, w, h, false);
    Tk(c, 12, 12, title);
    /* satir adimi kart yuksekliginden turetiliyor — 6 satirlik kart tasmiyor */
    int step = (h - 12 - 40) / (n > 0 ? n : 1);
    for (int i = 0; i < n; i++) {
        Tk(c, 12, 40 + i * step, keys[i]);
        out[i] = TR(c, 12, 38 + i * step, w - 26, &lv_font_montserrat_14,
                    C(ink), "--");
    }
}

static void build_health(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_HEALTH] = pg;

    static const char *kpi[5] = { "CPU temp", "Load avg", "RAM", "Disk free",
                                  "Throttled" };
    static const char *kkl[5] = { "State", "MCU load", "Awake time",
                                  "Retransmits", "Total print" };
    static const char *kln[6] = { "RSSI", "Transport", "Screen uptime",
                                  "Screen heap", "LVGL pool", "Firmware" };

    health_card(pg,  12,  12, 382, 172, "RASPBERRY PI",  kpi, 5, hz_lbl_pi);
    health_card(pg, 406,  12, 382, 172, "KLIPPER / MCU", kkl, 5, hz_lbl_kl);
    health_card(pg,  12, 196, 382, 178, "LINK / SCREEN", kln, 6, hz_lbl_ln);

    lv_obj_t *qb = mk_box(pg, 406, 196, 382, 178, false);
    /* kutuya dokunma -> PI NETWORK modali (Pi'nin wlan0 durumu + reconnect) */
    lv_obj_add_flag(qb, LV_OBJ_FLAG_CLICKABLE);
    tap_fx(qb);
    lv_obj_add_event_cb(qb, cb_pn_open, LV_EVENT_CLICKED, NULL);
    /* demo: QR karesi beyaz */
    lv_obj_t *qr = lv_obj_create(qb);
    lv_obj_set_size(qr, 126, 126);
    lv_obj_set_pos(qr, 16, 22);
    deck_style_bg_color(qr, lv_color_hex(0xffffff), 0);
    lv_obj_set_style_bg_opa(qr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(qr, 0, 0);
    lv_obj_set_style_radius(qr, 6, 0);
    lv_obj_set_style_pad_all(qr, 0, 0);
    lv_obj_clear_flag(qr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(qr, LV_OBJ_FLAG_CLICKABLE);   /* dokunus kutuya gecsin */
    lv_obj_t *ql = mk_label(qr, &lv_font_montserrat_12,
                            lv_color_hex(0x111111), "QR");
    lv_obj_center(ql);
    Tk(qb, 152, 30, "OPEN ON PHONE");
    hz_lbl_host = T(qb, 152, 52, &lv_font_montserrat_16, C(ink),
                    "mainsail.local");
    hz_lbl_ip = Tdim(qb, 152, 76, "");
    Tdim(qb, 152, 100, "Camera and full settings");
    Tdim(qb, 152, 118, "live in the browser.");
    Tk(qb, 152, 144, "Tap here for Pi network");

    health_render();
}

/* ============================== SAYFA: HUBS ==============================
 * Settings > HUBS. Ayni ESP-NOW hub'ina bagli DIGER node'lari yonetir.
 *
 * MIMARI NOTU (neden ekran disinda hicbir sey degismedi):
 *   - esp_bridge.cfg icinde "allow_gcode: *" var; ekran istedigi gcode'u
 *     hub uzerinden Klipper'a gonderebiliyor (deck_gcode).
 *   - esp_led.py zaten EB_LED_BRIGHT / EB_LED_TEST komutlarini kaydediyor.
 *   - Kasa ledi dogrudan SET_PIN ile suruluyor (bkz. case_light_set); ic
 *     makro cagirmiyoruz, cunku bridge onlari node'lara kapatiyor.
 *   - Ekran zaten "led.*" ve "pin.*" desenlerine abone (HUB_SUBSCRIBE), yani
 *     durum geri bildirimi de mevcut hatta akiyor.
 *   Sonuc: hub firmware'i, node firmware'i ve esp_bridge.py'ye dokunulmadi.
 * ======================================================================= */

/* "r,g,b" -> lv_color_t; bozuk metinde sonar renk dondurur */
static lv_color_t hub_rgb_color(const char *s) {
    int r = 0, g = 0, b = 0;
    if (s && s[0] && sscanf(s, "%d,%d,%d", &r, &g, &b) == 3) {
        if (r < 0) r = 0; if (r > 255) r = 255;
        if (g < 0) g = 0; if (g > 255) g = 255;
        if (b < 0) b = 0; if (b > 255) b = 255;
        return lv_color_make((uint8_t)r, (uint8_t)g, (uint8_t)b);
    }
    return C(dim);
}

static void hub_render(void) {
    if (cur_page != PG_HUB) return;
    bool on  = (M.hled_b > 0) && M.hled_fx[0] && strcmp(M.hled_fx, "off") != 0;
    bool seen = (M.hled_b >= 0) || M.hled_st[0];

    if (hb_state_lbl) {
        lbl_set(hb_state_lbl, !seen ? "NO DATA" : (on ? "ON" : "OFF"));
        deck_style_text_color(hb_state_lbl,
                                    !seen ? C(dim) : (on ? C(good) : C(muted)), 0);
    }
    if (hb_dot) {
        deck_style_bg_color(hb_dot,
                                  !seen ? C(dim) : (on ? C(good) : C(muted)), 0);
    }
    if (hb_st)  lbl_set(hb_st,  M.hled_st[0]  ? M.hled_st  : "--");
    if (hb_fx)  lbl_set(hb_fx,  M.hled_fx[0]  ? M.hled_fx  : "--");
    if (hb_rgb) lbl_set(hb_rgb, M.hled_rgb[0] ? M.hled_rgb : "--");
    if (hb_br) {
        if (M.hled_b >= 0) lbl_fmt(hb_br, "%d / 255", M.hled_b);
        else               lbl_set(hb_br, "--");
    }
    if (hb_swatch)
        deck_style_bg_color(hb_swatch, hub_rgb_color(M.hled_rgb), 0);
    if (hb_sl && M.hled_b >= 0 && !lv_obj_has_state(hb_sl, LV_STATE_PRESSED))
        lv_slider_set_value(hb_sl, M.hled_b, LV_ANIM_OFF);
    if (hb_sl_lbl) lbl_fmt(hb_sl_lbl, "%d", M.hled_b >= 0 ? M.hled_b : 0);

    if (hb_case_lbl) {
        lbl_set(hb_case_lbl, M.led_on ? "ON" : "OFF");
        deck_style_text_color(hb_case_lbl, M.led_on ? C(good) : C(muted), 0);
    }
    if (hb_case_tg) {
        if (M.led_on) lv_obj_add_state(hb_case_tg, LV_STATE_CHECKED);
        else          lv_obj_clear_state(hb_case_tg, LV_STATE_CHECKED);
    }
    if (hb_node_lbl[0]) {
        /* Radyo anahtari yoksa link hic kurulamaz; onu ayri yaz. Anahtar
         * varsa durumun yanina parmak izini koy (hub ile ayni olmali). */
        if (!M.pair_ok && M.pair_fp[0]) {
            lbl_set(hb_node_lbl[0], "NOT PAIRED");
            deck_style_text_color(hb_node_lbl[0], C(dang_bd), 0);
        } else {
            char s[40];
            snprintf(s, sizeof(s), "%s%s%s", M.link ? "online" : "no link",
                     M.pair_fp[0] ? "  " : "", M.pair_fp);
            lbl_set(hb_node_lbl[0], s);
            deck_style_text_color(hb_node_lbl[0],
                                        M.link ? C(good) : C(dang_bd), 0);
        }
    }
    if (hb_node_lbl[1]) {
        lbl_set(hb_node_lbl[1], seen ? "online" : "silent");
        deck_style_text_color(hb_node_lbl[1],
                                    seen ? C(good) : C(muted), 0);
    }
    if (hb_node_lbl[2]) lbl_set(hb_node_lbl[2], M.led_on ? "on" : "off");
}

static void hub_bright(int v) {
    if (v < 0) v = 0; if (v > 255) v = 255;
    char g[32];
    snprintf(g, sizeof(g), "EB_LED_BRIGHT VALUE=%d", v);
    deck_gcode(g);
    M.hled_b = v;
    if (v > 0) M.hled_last_b = v;
    hub_render();
}

static void cb_hb_on(lv_event_t *e) {
    (void)e;
    int v = M.hled_last_b > 0 ? M.hled_last_b : 40;
    /* olasi bir "off" override'i da temizle, yoksa parlaklik geri gelmez */
    deck_gcode("EB_LED_TEST HOLD=0");
    hub_bright(v);
    ui_toast("LED node on");
}
static void cb_hb_off(lv_event_t *e) {
    (void)e;
    if (M.hled_b > 0) M.hled_last_b = M.hled_b;
    hub_bright(0);
    ui_toast("LED node off");
}
static void cb_hb_slider(lv_event_t *e) {
    lv_obj_t *s = lv_event_get_target(e);
    hub_bright((int)lv_slider_get_value(s));
}
static void cb_hb_clear(lv_event_t *e) {
    (void)e;
    deck_gcode("EB_LED_TEST HOLD=0");
    ui_toast("Override cleared");
}
static void cb_hb_case(lv_event_t *e) {
    (void)e;
    case_light_set(!M.led_on);
    ui_toast(M.led_on ? "Case light OFF" : "Case light ON");
}
/* efekt denemesi: 20 sn'lik override, sonra kendi kararina geri doner */
static void cb_hb_fx(lv_event_t *e) {
    const char *fx = (const char *)lv_event_get_user_data(e);
    char g[64];
    snprintf(g, sizeof(g), "EB_LED_TEST FX=%s RGB=%s P=1 HOLD=20", fx,
             M.hled_rgb[0] ? M.hled_rgb : "255,255,255");
    deck_gcode(g);
    char m[40];
    snprintf(m, sizeof(m), "Test: %s (20 s)", fx);
    ui_toast(m);
}

/* etiket + sagda deger satiri */
static void hub_row(lv_obj_t *c, int y, const char *k, lv_obj_t **out) {
    Tk(c, 12, y + 2, k);
    *out = TR(c, 12, y, 358, &lv_font_montserrat_14, C(ink), "--");
}

static void build_hub(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_HUB] = pg;

    /* ---------------- sol kart: LED node ---------------- */
    lv_obj_t *c = mk_box(pg, 12, 12, 382, 362, false);
    Tk(c, 12, 12, "STATUS LED NODE");

    hb_dot = lv_obj_create(c);
    lv_obj_set_size(hb_dot, 10, 10);
    lv_obj_set_pos(hb_dot, 12, 42);
    lv_obj_set_style_radius(hb_dot, 5, 0);
    lv_obj_set_style_border_width(hb_dot, 0, 0);
    lv_obj_set_style_bg_opa(hb_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(hb_dot, 0, 0);
    lv_obj_clear_flag(hb_dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(hb_dot, LV_OBJ_FLAG_CLICKABLE);

    hb_state_lbl = T(c, 30, 32, &lv_font_montserrat_20, C(ink), "--");

    hb_swatch = lv_obj_create(c);
    lv_obj_set_size(hb_swatch, 44, 30);
    lv_obj_set_pos(hb_swatch, 326, 30);
    lv_obj_set_style_radius(hb_swatch, 6, 0);
    lv_obj_set_style_border_width(hb_swatch, 1, 0);
    deck_style_border_color(hb_swatch, C(line), 0);
    lv_obj_set_style_bg_opa(hb_swatch, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(hb_swatch, 0, 0);
    lv_obj_clear_flag(hb_swatch, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(hb_swatch, LV_OBJ_FLAG_CLICKABLE);

    hub_row(c, 76,  "Rule",       &hb_st);
    hub_row(c, 104, "Effect",     &hb_fx);
    hub_row(c, 132, "Colour",     &hb_rgb);
    hub_row(c, 160, "Brightness", &hb_br);

    Tk(c, 12, 194, "Brightness 0-255");
    hb_sl_lbl = TR(c, 12, 192, 358, &lv_font_montserrat_14, C(ink), "0");
    hb_sl = mk_slim(c, 12, 216, 358, true, cb_hb_slider, NULL);
    lv_slider_set_range(hb_sl, 0, 255);

    mk_btn(c,  12, 244, 175, 46, "LED ON",  BK_PRI,
           &lv_font_montserrat_16, cb_hb_on,  NULL);
    mk_btn(c, 195, 244, 175, 46, "LED OFF", BK_DAN,
           &lv_font_montserrat_16, cb_hb_off, NULL);
    mk_btn(c,  12, 300, 358, 40, "CLEAR TEST OVERRIDE", BK_DEF,
           &lv_font_montserrat_14, cb_hb_clear, NULL);

    /* ---------------- sag ust: kasa ledi ---------------- */
    lv_obj_t *cl = mk_box(pg, 406, 12, 382, 96, false);
    Tk(cl, 12, 12, "CASE LIGHT");
    hb_case_lbl = T(cl, 12, 32, &lv_font_montserrat_20, C(ink), "--");
    Tdim(cl, 12, 62, "Discovered light output");
    hb_case_tg = mk_toggle(cl, 326, 36, M.led_on, cb_hb_case, NULL);

    /* ---------------- sag orta: node listesi ---------------- */
    lv_obj_t *nl = mk_box(pg, 406, 120, 382, 110, false);
    Tk(nl, 12, 12, "NODES ON THIS HUB");
    {
        static const char *nn[3] = { "display (this screen)",
                                     "statusled (LED node)",
                                     "case light pin" };
        for (int i = 0; i < 3; i++) {
            Tk(nl, 12, 38 + i * 22, nn[i]);
            hb_node_lbl[i] = TR(nl, 12, 36 + i * 22, 358,
                                &lv_font_montserrat_12, C(ink), "--");
        }
    }

    /* ---------------- sag alt: efekt denemesi ---------------- */
    lv_obj_t *fxb = mk_box(pg, 406, 242, 382, 132, false);
    Tk(fxb, 12, 12, "EFFECT TEST - 20 s, then back to auto");
    {
        static const char *fx[6] = { "solid", "pulse", "chase",
                                     "breathe", "rainbow", "fire" };
        for (int i = 0; i < 6; i++)
            mk_btn(fxb, 12 + (i % 3) * 118, 36 + (i / 3) * 46, 110, 40,
                   fx[i], BK_DEF, &lv_font_montserrat_12, cb_hb_fx,
                   (void *)fx[i]);
    }

    hub_render();
}

/* ============================ SAYFA: EXCLUDE ============================ */
static char pending_excl[48];
/* Bekleyen skip'ler: komut Klipper kuyrugunda gecikebilir (orn. PRINT_START
 * calisirken). Klipper "excluded" diyene kadar isaret YAPISKAN kalir. */
static char excl_pend[4][48];
static uint32_t excl_pend_tick[4];
static uint8_t excl_pend_n = 0;

static void excl_pend_add(const char *name) {
    for (int i = 0; i < excl_pend_n; i++)
        if (strcmp(excl_pend[i], name) == 0) return;
    if (excl_pend_n >= 4) {   /* en eskisini dusur */
        for (int i = 1; i < 4; i++) {
            strcpy(excl_pend[i - 1], excl_pend[i]);
            excl_pend_tick[i - 1] = excl_pend_tick[i];
        }
        excl_pend_n = 3;
    }
    strlcpy(excl_pend[excl_pend_n], name, sizeof(excl_pend[0]));
    excl_pend_tick[excl_pend_n] = lv_tick_get();
    excl_pend_n++;
}
static void excl_pend_remove(int i) {
    for (int j = i + 1; j < excl_pend_n; j++) {
        strcpy(excl_pend[j - 1], excl_pend[j]);
        excl_pend_tick[j - 1] = excl_pend_tick[j];
    }
    excl_pend_n--;
}
/* objs cevabina bekleyenleri uygula (ui_objs_end cagirir) */
static void excl_pend_apply(void) {
    uint32_t now = lv_tick_get();
    for (int i = excl_pend_n - 1; i >= 0; i--) {
        if (now - excl_pend_tick[i] > 180000) { excl_pend_remove(i); continue; }
        for (int k = 0; k < M.nobj; k++) {
            if (strcmp(M.objs[k], excl_pend[i]) != 0) continue;
            if (M.objflag[k] == 1) excl_pend_remove(i);   /* onaylandi */
            else M.objflag[k] = 1;   /* hala kuyrukta: cizili GOSTERMEYE devam */
            break;
        }
    }
}
static void excl_delayed_refresh(lv_timer_t *t) {
    (void)t;
    req_objs();   /* Klipper komutu islesin diye 1.2 sn sonra dogrula */
}
static void act_do_excl(void) {
    char g[72];
    snprintf(g, sizeof(g), "EXCLUDE_OBJECT NAME=\"%s\"", pending_excl);
    deck_gcode(g);
    ui_toast("Object excluded");
    excl_pend_add(pending_excl);
    /* iyimser: hemen ustu cizili goster */
    for (int i = 0; i < M.nobj; i++) {
        if (strcmp(M.objs[i], pending_excl) == 0) { M.objflag[i] = 1; break; }
    }
    objs_render();
    lv_timer_t *t = lv_timer_create(excl_delayed_refresh, 1200, NULL);
    lv_timer_set_repeat_count(t, 1);
}
static void cb_obj_skip(lv_event_t *e) {
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    if (idx < 0 || idx >= M.nobj) return;
    strlcpy(pending_excl, M.objs[idx], sizeof(pending_excl));
    char q[80];
    snprintf(q, sizeof(q), "Skip object %s?", pending_excl);
    show_confirm(q, act_do_excl);
}
/* ---- ustten gorunum (plate) ----
 * demo: box(12,12,346,362) icinde "c2" panel; pad 10/12 -> 322x316 @ (12,34) */
#define PLATE_W 318
#define PLATE_H 312

/* nokta poligonun icinde mi (ray casting, bed koordinatlari) */
static bool obj_pip(int idx, float x, float y) {
    int n = M.obj_np[idx];
    if (n < 3) return false;
    bool in = false;
    for (int i = 0, j = n - 1; i < n; j = i++) {
        float xi = M.obj_poly[idx][i][0], yi = M.obj_poly[idx][i][1];
        float xj = M.obj_poly[idx][j][0], yj = M.obj_poly[idx][j][1];
        if (((yi > y) != (yj > y)) &&
            (x < (xj - xi) * (y - yi) / (yj - yi) + xi))
            in = !in;
    }
    return in;
}
static void cb_plate_tap(lv_event_t *e) {
    (void)e;
    if (!exl_plate || M.bed_w <= 0) return;
    lv_indev_t *ind = lv_indev_active();
    if (!ind) return;
    lv_point_t p;
    lv_indev_get_point(ind, &p);
    lv_area_t a;
    lv_obj_get_coords(exl_plate, &a);
    float lx = (float)(p.x - a.x1 - 1);            /* sadece border */
    float ly = (float)(p.y - a.y1 - 1);
    float bx = (lx - exl_ox) / exl_scale;
    float by = (float)M.bed_h - (ly - exl_oy) / exl_scale;

    /* 1) tam isabet; 2) yoksa 40px yaricapta EN YAKIN obje */
    int hit = -1;
    for (int i = 0; i < M.nobj; i++) {
        if (obj_pip(i, bx, by)) { hit = i; break; }
    }
    if (hit < 0) {
        float bestd = 40.0f * 40.0f;
        for (int i = 0; i < M.nobj; i++) {
            int n = M.obj_np[i];
            if (n < 3) continue;
            float cx = 0, cy = 0;
            for (int k = 0; k < n; k++) {
                cx += exl_ox + M.obj_poly[i][k][0] * exl_scale;
                cy += exl_oy + (M.bed_h - M.obj_poly[i][k][1]) * exl_scale;
            }
            cx /= n;
            cy /= n;
            float d = (lx - cx) * (lx - cx) + (ly - cy) * (ly - cy);
            if (d < bestd) { bestd = d; hit = i; }
        }
    }
    if (hit < 0) return;
    if (M.objflag[hit] == 1) { ui_toast("Already skipped"); return; }
    strlcpy(pending_excl, M.objs[hit], sizeof(pending_excl));
    char q[80];
    snprintf(q, sizeof(q), "Skip object %s?", pending_excl);
    show_confirm(q, act_do_excl);
}
static void plate_render(void) {
    if (!exl_plate) return;
    lv_obj_clean(exl_plate);
    if (exl_bed_lbl) {
        if (M.bed_w > 0)
            lbl_fmt(exl_bed_lbl, "%d x %d mm", M.bed_w, M.bed_h);
        else
            lbl_set(exl_bed_lbl, "-- x -- mm");
    }
    bool any = false;
    for (int i = 0; i < M.nobj; i++)
        if (M.obj_np[i] >= 3) any = true;
    if (M.bed_w <= 0 || !any) {
        lv_obj_t *pt = mk_label(exl_plate, &lv_font_montserrat_12, C(dim),
                                "Top-view object map\n(no data)");
        lv_obj_set_style_text_align(pt, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_center(pt);
        return;
    }
    float sx = (float)PLATE_W / (float)M.bed_w;
    float sy = (float)PLATE_H / (float)M.bed_h;
    exl_scale = sx < sy ? sx : sy;
    exl_ox = (int)((PLATE_W - M.bed_w * exl_scale) / 2);
    exl_oy = (int)((PLATE_H - M.bed_h * exl_scale) / 2);
    for (int i = 0; i < M.nobj; i++) {
        int n = M.obj_np[i];
        if (n < 3) continue;
        int x0 = 9999, y0 = 9999, x1 = -9999, y1 = -9999;
        for (int k = 0; k < n; k++) {
            int px = (int)(exl_ox + M.obj_poly[i][k][0] * exl_scale);
            int py = (int)(exl_oy + (M.bed_h - M.obj_poly[i][k][1]) * exl_scale);
            if (px < x0) x0 = px;
            if (py < y0) y0 = py;
            if (px > x1) x1 = px;
            if (py > y1) y1 = py;
        }
        int bw = x1 - x0, bh = y1 - y0;
        if (bw < 12) bw = 12;
        if (bh < 12) bh = 12;

        /* demo: dolgulu yuvarlak dikdortgen (skip -> dim + ustu cizili) */
        lv_color_t col = (M.objflag[i] == 1) ? C(dim)
                       : (M.objflag[i] == 2) ? C(accent) : C(cha);
        lv_obj_t *r = lv_obj_create(exl_plate);
        lv_obj_set_size(r, bw, bh);
        lv_obj_set_pos(r, x0, y0);
        lv_obj_set_style_radius(r, 6, 0);
        lv_obj_set_style_border_width(r, 2, 0);
        deck_style_border_color(r, col, 0);
        lv_obj_set_style_pad_all(r, 0, 0);
        deck_style_bg_color(r,
            (M.objflag[i] == 1) ? C(card2)
                                : ((M.objflag[i] == 2) ? C(sel) : col), 0);
        /* parca opakligi — tam obje opa'si layer tahsis eder, ondan kacin */
        lv_obj_set_style_bg_opa(r, (M.objflag[i] == 2) ? LV_OPA_COVER
                                                       : LV_OPA_20, 0);
        lv_obj_clear_flag(r, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE);

        char nb[8];
        snprintf(nb, sizeof(nb), "%d", (i + 1) % 100);
        lv_obj_t *nl = mk_label(r, &lv_font_montserrat_12,
                                (M.objflag[i] == 1) ? C(dim) : C(ink), nb);
        if (M.objflag[i] == 1)
            lv_obj_set_style_text_decor(nl, LV_TEXT_DECOR_STRIKETHROUGH, 0);
        lv_obj_center(nl);
    }
}

/* demo: box(10, i*61, 394, 53) satirlari; sag ust "N excluded" */
static void objs_render(void) {
    if (!exl_list) return;
    lv_obj_clean(exl_list);

    int nex = 0;
    for (int i = 0; i < M.nobj; i++) if (M.objflag[i] == 1) nex++;
    if (exl_hdr) lbl_fmt(exl_hdr, "OBJECTS - %d", M.nobj);
    if (exl_cnt) lbl_fmt(exl_cnt, "%d excluded", nex);

    if (M.nobj == 0) {
        lv_obj_t *l = mk_label(exl_list, &lv_font_montserrat_14, C(dim),
                               M.obj_loading
                                   ? "Loading from hub..."
                                   : "No objects.\nStart a print with "
                                     "\"Label objects\"\nenabled in the "
                                     "slicer.");
        lv_obj_set_pos(l, 12, 8);
        plate_render();
        return;
    }
    for (int i = 0; i < M.nobj; i++) {
        int fl = M.objflag[i];
        lv_obj_t *r = mk_box(exl_list, 10, i * 61, 394, 53, false);
        if (fl == 2) deck_style_border_color(r, C(accent), 0);

        char nb[8];
        snprintf(nb, sizeof(nb), "%d", (i + 1) % 100);
        Tk(r, 10, 20, nb);

        lv_obj_t *t = mk_label(r, &lv_font_montserrat_14,
                               fl == 1 ? C(dim) : C(ink), M.objs[i]);
        if (fl == 1)
            lv_obj_set_style_text_decor(t, LV_TEXT_DECOR_STRIKETHROUGH, 0);
        lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);
        lv_obj_set_width(t, fl == 2 ? 170 : 250);
        lv_obj_set_pos(t, 34, 18);

        if (fl == 2) {
            lv_obj_t *ch = mk_btn(r, 216, 15, 76, 24, "printing", BK_DEF,
                                  &lv_font_montserrat_12, NULL, NULL);
            lv_obj_clear_flag(ch, LV_OBJ_FLAG_CLICKABLE);
            deck_style_border_color(ch, C(accent), 0);
            lv_obj_t *chl = lv_obj_get_child(ch, 0);
            if (chl) deck_style_text_color(chl, C(accent), 0);
        }
        {   /* demo: SKIP duz buton + accent yazi; undo notr */
            lv_obj_t *sk = mk_btn(r, 320, 10, 64, 32,
                                  fl == 1 ? "undo" : "SKIP", BK_DEF,
                                  &lv_font_montserrat_12, cb_obj_skip,
                                  (void *)(intptr_t)i);
            lv_obj_t *skl = lv_obj_get_child(sk, 0);
            if (skl && fl != 1) deck_style_text_color(skl, C(accent), 0);
        }
    }
    plate_render();
}
void ui_objs_begin(int n) {
    (void)n;
    M.nobj = 0;
    M.obj_loading = true;
    memset(M.obj_np, 0, sizeof(M.obj_np));
    obj_req_tick = lv_tick_get();
}
void ui_objs_add(int flag, const char *name) {
    if (M.nobj >= 24) return;
    M.objflag[M.nobj] = (uint8_t)flag;
    M.obj_np[M.nobj] = 0;
    strlcpy(M.objs[M.nobj], name, sizeof(M.objs[0]));
    M.nobj++;
}
void ui_objs_bed(int w, int h) {
    if (w > 0 && h > 0) { M.bed_w = w; M.bed_h = h; }
}
void ui_objs_poly(int idx, const int16_t *xy, int npts) {
    if (idx < 0 || idx >= 24 || npts < 3) return;
    if (npts > 12) npts = 12;
    for (int k = 0; k < npts; k++) {
        M.obj_poly[idx][k][0] = xy[k * 2];
        M.obj_poly[idx][k][1] = xy[k * 2 + 1];
    }
    M.obj_np[idx] = (uint8_t)npts;
}
void ui_objs_end(void) {
    M.obj_loading = false;
    excl_pend_apply();   /* kuyruktaki skip'ler cizili kalsin */
    objs_render();
}

/* ============================ SAYFA: EXCLUDE ============================
 * demo PAGES.exclude — solda bed ustten gorunum, sagda obje listesi        */
static void build_exclude(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_EXCL] = pg;

    /* ---------------- sol: bed ustten gorunum ---------------- */
    lv_obj_t *lc = mk_box(pg, 12, 12, 346, 362, false);
    Tk(lc, 12, 12, "BED TOP VIEW");
    exl_bed_lbl = TR(lc, 12, 12, 320, &lv_font_montserrat_12, C(dim),
                     "-- x -- mm");
    exl_plate = mk_box(lc, 12, 34, 320, 316, true);
    lv_obj_add_flag(exl_plate, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(exl_plate, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(exl_plate, cb_plate_tap, LV_EVENT_CLICKED, NULL);

    /* ---------------- sag: obje listesi ---------------- */
    lv_obj_t *rc = mk_box(pg, 370, 12, 418, 362, false);
    exl_hdr = Tk(rc, 12, 12, "OBJECTS - 0");
    exl_cnt = TR(rc, 12, 12, 392, &lv_font_montserrat_12, C(dim),
                 "0 excluded");

    exl_list = lv_obj_create(rc);
    lv_obj_set_size(exl_list, 416, 318);
    lv_obj_set_pos(exl_list, 0, 34);
    lv_obj_set_style_bg_opa(exl_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(exl_list, 0, 0);
    lv_obj_set_style_pad_all(exl_list, 0, 0);
    lv_obj_set_scroll_dir(exl_list, LV_DIR_VER);

    objs_render();
}
/* ============================ SAYFA: WIFI SETUP ============================ */
/* Baglanti degerleri (SSID/sifre/Moonraker IP+port) NVS'e ino uzerinden
 * yazilir. "Test" once kaydeder, sonra ino'daki test makinesini baslatir;
 * sonuc satirlari ui_wifi_test_line() ile buraya akar. Test sirasinda
 * ESP-NOW kisa sure kesilir (ino LR protokolunu gecici kaldirir). */

static void wf_save_from_fields(void) {
    if (wf_ssid_ta) strlcpy(M.w_ssid, lv_textarea_get_text(wf_ssid_ta), sizeof(M.w_ssid));
    if (wf_pass_ta) strlcpy(M.w_pass, lv_textarea_get_text(wf_pass_ta), sizeof(M.w_pass));
    if (wf_ip_ta)   strlcpy(M.w_ip,   lv_textarea_get_text(wf_ip_ta),   sizeof(M.w_ip));
    if (wf_api_ta)  strlcpy(M.w_api,  lv_textarea_get_text(wf_api_ta),  sizeof(M.w_api));
    if (wf_port_ta) M.w_port = atoi(lv_textarea_get_text(wf_port_ta));
    if (M.w_port <= 0 || M.w_port > 65535) M.w_port = 7125;
    deck_wifi_save(M.w_ssid, M.w_pass, M.w_ip, M.w_port);
    deck_wifi_api_save(M.w_api);
}
static void cb_wf_test(lv_event_t *e) {
    (void)e;
    wf_save_from_fields();
    M.wtest_n = 0;
    wifi_test_render();
    deck_wifi_test();
}
/* OTA: hub linkini dusurup panel uzerinde yukleme sunucusu acar */
static void act_wf_ota(void) {
    wf_save_from_fields();
    M.wtest_n = 0;
    wifi_test_render();
    deck_ota_start();
}
static void cb_wf_ota(lv_event_t *e) {
    (void)e;
    show_confirm("Start OTA update mode?\nThe hub link drops until it finishes.",
                 act_wf_ota);
}
static void cb_wf_scan(lv_event_t *e) {
    (void)e;
    if (M.w_scanning) return;
    M.w_scanning = true;
    M.wnet_n = 0;
    if (wf_scan_lbl) lbl_set(wf_scan_lbl, "scanning...");
    wifi_nets_render();
    deck_wifi_scan();
}
static void cb_wf_pick(lv_event_t *e) {
    int i = (int)(intptr_t)lv_event_get_user_data(e);
    if (i < 0 || i >= M.wnet_n) return;
    strlcpy(M.w_ssid, M.wnet_name[i], sizeof(M.w_ssid));
    if (wf_ssid_ta) lv_textarea_set_text(wf_ssid_ta, M.w_ssid);
    wifi_nets_render();   /* secim vurgusu */
}

/* klavye: textarea odaklaninca ac, kapaninca alanlari kaydet */
static void cb_wf_kb_ready(lv_event_t *e) {
    (void)e;
    if (wf_kb) lv_obj_add_flag(wf_kb, LV_OBJ_FLAG_HIDDEN);
    wf_save_from_fields();
}
static void cb_wf_ta_focus(lv_event_t *e) {
    lv_obj_t *ta = (lv_obj_t *)lv_event_get_target(e);
    if (!wf_kb) return;
    lv_keyboard_set_textarea(wf_kb, ta);
    lv_keyboard_set_mode(wf_kb, (ta == wf_ip_ta || ta == wf_port_ta)
                                    ? LV_KEYBOARD_MODE_NUMBER
                                    : LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_obj_clear_flag(wf_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(wf_kb);
}

/* demo: 4 kucuk cubuk (RSSI). yuksekligi 3 + i*2.5 */
static void wf_bars(lv_obj_t *par, int x, int y, int rssi) {
    int n = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
    for (int i = 1; i <= 4; i++) {
        int h = 3 + (int)(i * 2.5f);
        lv_obj_t *b = lv_obj_create(par);
        lv_obj_set_size(b, 3, h);
        lv_obj_set_pos(b, x + (i - 1) * 5, y + (13 - h));
        deck_style_bg_color(b, i <= n ? C(good) : C(line), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(b, 0, 0);
        lv_obj_set_style_radius(b, 1, 0);
        lv_obj_set_style_pad_all(b, 0, 0);
        lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(b, LV_OBJ_FLAG_CLICKABLE);
    }
}

/* demo: box(10, 66 + i*54, 310, 46) — burada kaydirilabilir kapsayici ici */
static void wifi_nets_render(void) {
    if (!wf_list) return;
    lv_obj_clean(wf_list);
    if (M.w_scanning && M.wnet_n == 0) {
        lv_obj_t *l = mk_label(wf_list, &lv_font_montserrat_12, C(dim),
                               "searching 2.4 GHz channels...");
        lv_obj_set_pos(l, 2, 6);
        return;
    }
    if (M.wnet_n == 0) {
        lv_obj_t *l = mk_label(wf_list, &lv_font_montserrat_12, C(dim),
                               "no scan yet - press Scan");
        lv_obj_set_pos(l, 2, 6);
        return;
    }
    for (int i = 0; i < M.wnet_n; i++) {
        bool sel = (strcmp(M.wnet_name[i], M.w_ssid) == 0);
        lv_obj_t *r = mk_box(wf_list, 0, i * 54, 310, 46, false);
        lv_obj_add_flag(r, LV_OBJ_FLAG_CLICKABLE);
        tap_fx(r);
        lv_obj_add_event_cb(r, cb_wf_pick, LV_EVENT_CLICKED,
                            (void *)(intptr_t)i);

        wf_bars(r, 10, 16, M.wnet_rssi[i]);

        lv_obj_t *nm = mk_label(r, &lv_font_montserrat_14,
                                sel ? C(accent) : C(ink), M.wnet_name[i]);
        lv_label_set_long_mode(nm, LV_LABEL_LONG_DOT);
        lv_obj_set_width(nm, 150);
        lv_obj_set_pos(nm, 38, 14);

        char rb[24];
        snprintf(rb, sizeof(rb), "%s%d dBm",
                 M.wnet_lock[i] ? LV_SYMBOL_EYE_CLOSE " " : "",
                 M.wnet_rssi[i]);
        TR(r, 10, 16, 288, &lv_font_montserrat_12, C(dim), rb);
    }
}
static void wifi_test_render(void) {
    if (!wf_test_lbl) return;
    char buf[3 * 64 + 8] = "";
    int start = M.wtest_n > 3 ? M.wtest_n - 3 : 0;   /* demo: son 3 satir */
    for (int i = start; i < M.wtest_n; i++) {
        strlcat(buf, M.wtest[i], sizeof(buf));
        if (i < M.wtest_n - 1) strlcat(buf, "\n", sizeof(buf));
    }
    lbl_set(wf_test_lbl, !M.w_ssid[0] ? "Select a network, enter its password, then Connect." :
            !M.w_ip[0] ? "Enter your Moonraker address, then Connect." : M.wtest_n ? buf : "Press Connect to save and connect.");
    if (wf_stat_lbl) {
        /* demo: kart sag ustunde ozet durum */
        const char *st = "not tested";
        lv_color_t col = C(dim);
        if (!M.w_ssid[0] || !M.w_ip[0]) {
            st = "setup required"; col = C(accent);
        } else if (M.wtest_n) {
            const char *last = M.wtest[M.wtest_n - 1];
            if (strstr(last, "OK") || strstr(last, "ok")) {
                st = "link OK"; col = C(good);
            } else if (strstr(last, "FAIL") || strstr(last, "fail") ||
                       strstr(last, "error")) {
                st = "failed";  col = C(bad);
            } else {
                st = "testing..."; col = C(muted);
            }
        }
        lbl_set(wf_stat_lbl, st);
        deck_style_text_color(wf_stat_lbl, col, 0);
    }
}

/* ---- ino -> UI ---- */
void ui_wifi_prefs(int conn_mode, const char *ssid, const char *pass,
                   const char *ip, int port) {
    M.conn_mode = conn_mode ? 1 : 0;
    if (ssid) strlcpy(M.w_ssid, ssid, sizeof(M.w_ssid));
    if (pass) strlcpy(M.w_pass, pass, sizeof(M.w_pass));
    if (ip) strlcpy(M.w_ip, ip, sizeof(M.w_ip));
    if (port > 0 && port <= 65535) M.w_port = port;
    /* USB provisioning can arrive while this page is already open. Keep the
     * editable fields in sync, or Connect would save their stale values. */
    if (wf_ssid_ta) lv_textarea_set_text(wf_ssid_ta, M.w_ssid);
    if (wf_pass_ta) lv_textarea_set_text(wf_pass_ta, M.w_pass);
    if (wf_ip_ta) lv_textarea_set_text(wf_ip_ta, M.w_ip);
    if (wf_port_ta) { char value[8]; snprintf(value, sizeof(value), "%d", M.w_port); lv_textarea_set_text(wf_port_ta, value); }
    if (tb_state) ui_set_state(M.pstate, M.printing, M.paused, M.link);
}
void ui_wifi_api_pref(const char *api) {
    if (api) strlcpy(M.w_api, api, sizeof(M.w_api));
    if (wf_api_ta) lv_textarea_set_text(wf_api_ta, M.w_api);
}
void ui_wifi_nets_begin(int n) {
    (void)n;
    M.wnet_n = 0;
}
void ui_wifi_nets_add(const char *ssid, int rssi, int locked) {
    if (M.wnet_n >= 10 || !ssid || !ssid[0]) return;
    /* ayni SSID iki kez listelenmesin (coklu AP) */
    for (int i = 0; i < M.wnet_n; i++)
        if (strcmp(M.wnet_name[i], ssid) == 0) return;
    strlcpy(M.wnet_name[M.wnet_n], ssid, sizeof(M.wnet_name[0]));
    M.wnet_rssi[M.wnet_n] = rssi;
    M.wnet_lock[M.wnet_n] = locked ? 1 : 0;
    M.wnet_n++;
}
void ui_wifi_nets_end(void) {
    M.w_scanning = false;
    if (wf_scan_lbl) lbl_set(wf_scan_lbl, LV_SYMBOL_REFRESH " Scan");
    wifi_nets_render();
}
void ui_wifi_test_line(const char *txt) {
    if (!txt) return;
    if (M.wtest_n >= 5) {   /* kaydir */
        for (int i = 1; i < 5; i++)
            memcpy(M.wtest[i - 1], M.wtest[i], sizeof(M.wtest[0]));
        M.wtest_n = 4;
    }
    strlcpy(M.wtest[M.wtest_n], txt, sizeof(M.wtest[0]));
    M.wtest_n++;
    wifi_test_render();
}

/* demo ".fld": 34px yuksek, ustunde 11px "k" etiketi */
static lv_obj_t *wf_mk_ta(lv_obj_t *par, int x, int y, int w,
                          const char *label, const char *val, bool pwd,
                          bool num) {
    Tk(par, x, y, label);
    lv_obj_t *ta = lv_textarea_create(par);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_text(ta, val);
    lv_textarea_set_placeholder_text(ta, "tap to enter");
    if (pwd) lv_textarea_set_password_mode(ta, true);
    (void)num;
    lv_obj_set_size(ta, w, 34);
    lv_obj_set_pos(ta, x, y + 17);
    deck_style_bg_color(ta, C(field), 0);
    lv_obj_set_style_bg_opa(ta, LV_OPA_COVER, 0);
    deck_style_border_color(ta, C(line), 0);
    lv_obj_set_style_border_width(ta, 1, 0);
    lv_obj_set_style_radius(ta, 8, 0);
    lv_obj_set_style_pad_all(ta, 6, 0);
    deck_style_text_color(ta, C(ink), 0);
    lv_obj_set_style_text_font(ta, &lv_font_montserrat_14, 0);
    lv_obj_add_event_cb(ta, cb_wf_ta_focus, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(ta, cb_wf_ta_focus, LV_EVENT_CLICKED, NULL);
    return ta;
}

/* ============================ SAYFA: WIFI SETUP ============================
 * demo PAGES.wifi — solda ag listesi, sagda alanlar + test karti.
 * Degerler NVS'e ino uzerinden yazilir; test sirasinda ESP-NOW kisa sure
 * kesilir (ino LR protokolunu gecici kaldirir).                            */
static void build_wifi(void) {
    lv_obj_t *pg = mk_page();
    pages[PG_WIFI] = pg;

    /* ---------------- sol: ag listesi ---------------- */
    lv_obj_t *lc = mk_box(pg, 12, 12, 330, 362, false);
    T(lc, 10, 12, &lv_font_montserrat_14, C(ink), "Networks");
    lv_obj_t *sb = mk_btn(lc, 226, 8, 94, 34, LV_SYMBOL_REFRESH " Scan",
                          BK_DEF, &lv_font_montserrat_12, cb_wf_scan, NULL);
    wf_scan_lbl = lv_obj_get_child(sb, 0);

    wf_list = lv_obj_create(lc);
    lv_obj_set_size(wf_list, 310, 284);
    lv_obj_set_pos(wf_list, 10, 66);
    lv_obj_set_style_bg_opa(wf_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wf_list, 0, 0);
    lv_obj_set_style_pad_all(wf_list, 0, 0);
    lv_obj_set_scroll_dir(wf_list, LV_DIR_VER);

    /* ---------------- sag ust: alanlar ---------------- */
    lv_obj_t *fc = mk_box(pg, 354, 12, 434, 258, false);
    char pb[12];
    snprintf(pb, sizeof(pb), "%d", M.w_port);
    wf_ssid_ta = wf_mk_ta(fc, 12,  12, 410, "SSID",     M.w_ssid, false, false);
    wf_pass_ta = wf_mk_ta(fc, 12,  72, 410, "PASSWORD", M.w_pass, true,  false);
    wf_ip_ta   = wf_mk_ta(fc, 12, 132, 290, "MOONRAKER IP", M.w_ip, false, false);
    wf_port_ta = wf_mk_ta(fc, 312, 132, 110, "PORT",    pb,       false, true);
    wf_api_ta  = wf_mk_ta(fc, 12, 192, 410, "API KEY (optional)",
                          M.w_api, false, false);

    /* ---------------- sag alt: test karti ---------------- */
    lv_obj_t *tc = mk_box(pg, 354, 278, 434, 96, false);
    mk_btn(tc, 12, 8, 150, 36, LV_SYMBOL_PLAY " CONNECT", BK_PRI,
           &lv_font_montserrat_12, cb_wf_test, NULL);
    wf_stat_lbl = TR(tc, 12, 16, 410, &lv_font_montserrat_12, C(dim),
                     "not tested");
    wf_test_lbl = mk_label(tc, &lv_font_montserrat_12, C(muted), "not tested");
    lv_obj_set_pos(wf_test_lbl, 12, 50);
    lv_obj_set_width(wf_test_lbl, 410);
    lv_label_set_long_mode(wf_test_lbl, LV_LABEL_LONG_WRAP);

    /* klavye (layer_top; sayfa yikilirken page_destroy siler) */
    wf_kb = lv_keyboard_create(lv_layer_top());
    lv_obj_set_size(wf_kb, 800, 210);
    lv_obj_align(wf_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    deck_style_bg_color(wf_kb, C(field), LV_PART_MAIN);
    deck_style_bg_color(wf_kb, C(card2), LV_PART_ITEMS);
    deck_style_border_color(wf_kb, C(line), LV_PART_ITEMS);
    lv_obj_set_style_border_width(wf_kb, 1, LV_PART_ITEMS);
    lv_obj_set_style_radius(wf_kb, 8, LV_PART_ITEMS);
    deck_style_text_color(wf_kb, C(ink), LV_PART_ITEMS);
    lv_obj_add_flag(wf_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(wf_kb, cb_wf_kb_ready, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(wf_kb, cb_wf_kb_ready, LV_EVENT_CANCEL, NULL);

    wifi_nets_render();
    wifi_test_render();
}

/* ============================ SETTERLAR ============================ */
/* RSSI -> cubuk: harici antenli kaliprasyon (dipte ~-50 olculdu).
 * LR link ~-100 dBm'e kadar calisir: >=-60:4  >=-72:3  >=-85:2  alti:1 */
static void sig_apply(void) {
    if (!tb_sig[0]) return;
    int bars = 0;
    if (M.link) {
        if (!M.rssi_valid)               bars = 1;   /* bagli ama olcum yok */
        else if (M.rssi_dbm >= -60)      bars = 4;
        else if (M.rssi_dbm >= -72)      bars = 3;
        else if (M.rssi_dbm >= -85)      bars = 2;
        else                             bars = 1;
    }
    for (int i = 0; i < 4; i++) {
        lv_color_t c;
        if (!M.link)          c = C(dang_bd);          /* kopuk: soluk kirmizi */
        else if (i < bars)    c = (bars >= 3) ? C(good)
                                : (bars == 2 ? C(accent) : C(bad));
        else                  c = C(chip);
        deck_style_bg_color(tb_sig[i], c, 0);
    }
}
void ui_set_rssi(int dbm, bool valid) {
    if (M.rssi_dbm == dbm && M.rssi_valid == valid) return;
    M.rssi_dbm = dbm;
    M.rssi_valid = valid;
    sig_apply();
}
void ui_set_link(bool up) {
    bool was = M.link;
    M.link = up;
    sig_apply();
    estop_apply();
    if (up != was) ui_set_state(M.pstate, M.printing, M.paused, M.link);
    /* baglanti geri geldiyse acik sayfanin listesini yeniden iste
     * (istek link yokken kaybolmus olabilir) */
    if (up && !was) {
        if (cur_page == PG_MACRO)      req_macros();
        else if (cur_page == PG_FILES) req_files();
        else if (cur_page == PG_EXCL)  req_objs();
    }
}

void ui_set_bridge(bool up) {
    if (M.bridge_dn == !up) return;
    M.bridge_dn = !up;
    /* durum etiketini tazele (metni ui_set_state uretir) */
    ui_set_state(M.pstate, M.printing, M.paused, M.link);
}

void ui_set_pair(bool paired, const char *fp) {
    if (!fp) fp = "";
    if (M.pair_ok == paired && strcmp(M.pair_fp, fp) == 0) return;
    M.pair_ok = paired;
    strlcpy(M.pair_fp, fp, sizeof(M.pair_fp));
    if (cur_page == PG_HUB) hub_render();
}
void ui_set_printer_name(const char *name) {
    if (!name || !name[0]) return;
    if (strcmp(M.pname, name) == 0) return;
    strlcpy(M.pname, name, sizeof(M.pname));
    lbl_set(tb_name, M.pname);
    /* logo harfini guncelle */
    if (tb_logo_lbl) {
        char lb[2] = { M.pname[0], 0 };
        if (lb[0] >= 'a' && lb[0] <= 'z') lb[0] -= 32;
        lbl_set(tb_logo_lbl, lb);
    }
    /* ad uzayinca durum etiketi ustune binmesin: yeniden hizala */
    if (tb_name && tb_state) {
        lv_obj_update_layout(tb_name);
        lv_obj_align_to(tb_state, tb_name, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    }
}
void ui_set_state(const char *state, bool printing, bool paused, bool link_up) {
    M.printing = printing;
    M.paused = paused;
    home_layout(printing || paused);
    if (state != M.pstate) strlcpy(M.pstate, state ? state : "", sizeof(M.pstate));
    const char *txt;
    lv_color_t col;
    if (!M.w_ssid[0])   { txt = "Wi-Fi setup required"; col = C(accent); }
    else if (!M.w_ip[0]) { txt = "Printer setup required"; col = C(accent); }
    else if (!link_up)  { txt = "connecting..."; col = C(bad);    }
    /* Kopru oldu: hub Klipper'dan haber alamiyor, gosterecek TAZE hicbir sey
     * yok. Kirmizi "Error" degil - yazicida bir sorun oldugunu bilmiyoruz. */
    else if (M.bridge_dn) { txt = "no data";     col = C(accent); }
    else if (paused)    { txt = "Paused";        col = C(accent); }
    else if (printing)  { txt = "Printing";      col = C(accent); }
    else if (strcmp(M.pstate, "cancelled") == 0)
                        { txt = "Cancelled";     col = C(bad);    }
    else if (strcmp(M.pstate, "complete") == 0)
                        { txt = "Done";          col = C(good);   }
    else if (strcmp(M.pstate, "error") == 0)
                        { txt = "Error";         col = C(bad);    }
    else                { txt = "Ready";         col = C(good);   }
    if (tb_state) {
        lbl_set(tb_state, txt);
        deck_style_text_color(tb_state, col, 0);
        if (!M.w_ssid[0] || !M.w_ip[0]) lv_obj_add_flag(tb_state, LV_OBJ_FLAG_CLICKABLE);
        else lv_obj_remove_flag(tb_state, LV_OBJ_FLAG_CLICKABLE);
    }
    /* pause butonu gorseli */
    if (h_pause && h_pause_ic) {
        if (paused) {
            deck_style_bg_color(h_pause, C(good), 0);
            lbl_set(h_pause_ic, LV_SYMBOL_PLAY);
            deck_style_text_color(h_pause_ic, lv_color_hex(0xffffff), 0);
        } else {
            deck_style_bg_color(h_pause, C(accent), 0);
            lbl_set(h_pause_ic, LV_SYMBOL_PAUSE);
            deck_style_text_color(h_pause_ic, lv_color_hex(0x111111), 0);
        }
    }
}
void ui_set_progress(int pct) {
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    if (M.prog == pct) return;
    M.prog = pct;
    if (h_bar) lv_bar_set_value(h_bar, pct, LV_ANIM_OFF);
    lbl_fmt(h_pct, "%d", pct);
}
void ui_set_filename(const char *name) {
    const char *n = (name && name[0]) ? name : "No print";
    if (strcmp(M.fname, n) == 0) return;
    strlcpy(M.fname, n, sizeof(M.fname));
    lbl_set(h_file, M.fname);
}
void ui_set_layer(int cur, int total) {
    if (M.layer_c == cur && M.layer_m == total) return;
    M.layer_c = cur;
    M.layer_m = total;
    lbl_fmt(h_meta_layer, "Layer %d/%d", cur, total);
}
void ui_set_timeleft(const char *txt) {
    const char *t = txt ? txt : "";
    if (strcmp(M.tleft, t) == 0) return;
    strlcpy(M.tleft, t, sizeof(M.tleft));
    lbl_set(h_meta_left, M.tleft);
}
void ui_set_speed(int pct) {
    if (M.speed == pct) return;
    M.speed = pct;
    lbl_fmt(h_meta_speed, "%d%%", pct);
}
void ui_set_flow(int pct) {
    if (M.flow == pct) return;
    M.flow = pct;
    lbl_fmt(h_meta_flow, "%d%%", pct);
}
static void heat_txt(char *b, size_t n, int idx) {
    if (!M.heat_seen[idx]) { snprintf(b, n, "--"); return; }
    if (M.heat_has[idx])
        snprintf(b, n, "%d/%d\xC2\xB0", M.heat_cur[idx], M.heat_tgt[idx]);
    else
        snprintf(b, n, "%d\xC2\xB0", M.heat_cur[idx]);
}
void ui_set_heat(int idx, int cur, int target, bool has_target) {
    if (idx < 0 || idx >= UI_HEAT_N) return;
    if (M.heat_seen[idx] && M.heat_cur[idx] == cur &&
        M.heat_tgt[idx] == target && M.heat_has[idx] == has_target)
        return;
    M.heat_seen[idx] = true;
    M.heat_cur[idx] = cur;
    M.heat_tgt[idx] = target;
    M.heat_has[idx] = has_target;
    if (t_val[idx]) {
        char tb[16];
        sens_str(tb, sizeof(tb), idx);
        lbl_set(t_val[idx], tb);
        if (t_sub[idx]) {
            char ts[24];
            sens_sub(ts, sizeof(ts), idx);
            lbl_set(t_sub[idx], ts);
        }
    }
    temp_rest_refresh();
    if (idx < 3) {
        /* demo: buyuk deger sadece "218°", yaninda muted "/ 220" */
        char hb[16];
        snprintf(hb, sizeof(hb), "%d\xC2\xB0", M.heat_cur[idx]);
        if (h_heat_v[idx]) lbl_set(h_heat_v[idx], hb);
        char sb[20];
        if (M.heat_has[idx] && M.heat_tgt[idx] > 0)
            snprintf(sb, sizeof(sb), "/ %d", M.heat_tgt[idx]);
        else
            snprintf(sb, sizeof(sb), "/ off");
        if (h_heat_sub[idx]) {
            lbl_set(h_heat_sub[idx], sb);

        }
    } else {
        home_extra_refresh();
    }
    if (idx == UI_HEAT_CHAMBER && t_ch_cur) {
        char c[16];
        snprintf(c, sizeof(c), "%d\xC2\xB0", cur);
        lbl_set(t_ch_cur, c);
    }
    /* alarm: Power Bay / XY Drivers asiri isinma */
    int th = HEAT_ALARM[idx];
    if (th > 0) {
        bool over = (cur >= th);
        if (t_val[idx])
            deck_style_text_color(t_val[idx],
                                        over ? C(bad) : heat_col(idx), 0);
        if (over && !heat_alarm_fired[idx]) {
            heat_alarm_fired[idx] = true;
            char m[64];
            snprintf(m, sizeof(m), "%s %d\xC2\xB0\x43 - check cooling!",
                     HEAT_NAME[idx], cur);
            show_alert(m);
        } else if (!over && cur <= th - 5) {
            heat_alarm_fired[idx] = false;
        }
    }
}

/* ============ ek [temperature_sensor] nesneleri (ui_xtra_*) ============
 * Sketch her turda begin/add.../end cagirir; liste veya degerler degistiyse
 * kartlar/legend yeniden kurulur (Temp sayfasi aciksa), degismediyse hicbir
 * sey yapilmaz.                                                            */
static int  xtra_pend_n;
static char xtra_pend_nm[UI_XTRA_MAX][20];
static int  xtra_pend_v[UI_XTRA_MAX];

/* "PI CPU" -> "PI", "MCU" -> "MCU", "Driver_Z" -> "DRI" */
static void xtra_short(char *out, size_t n, const char *name) {
    size_t o = 0;
    for (const char *p = name; *p && o < 3 && o + 1 < n; p++) {
        if (*p == ' ' || *p == '_' || *p == '-') break;
        char c = *p;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        out[o++] = c;
    }
    if (!o && n > 1) out[o++] = '?';
    out[o] = 0;
}

void ui_xtra_begin(void) { xtra_pend_n = 0; }

void ui_xtra_add(const char *name, float val) {
    if (!name || !*name || xtra_pend_n >= UI_XTRA_MAX) return;
    int i = xtra_pend_n++;
    strlcpy(xtra_pend_nm[i], name, sizeof(xtra_pend_nm[i]));
    /* kart basligi buyuk harf (HEAT_CAPS ile ayni gorunum) */
    for (char *p = xtra_pend_nm[i]; *p; p++) {
        if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 'a' + 'A');
        else if (*p == '_') *p = ' ';
    }
    xtra_pend_v[i] = (int)lroundf(val);
}

void ui_xtra_end(void) {
    bool list_ch = (xtra_pend_n != M.nxtra);
    bool val_ch  = false;
    for (int i = 0; i < xtra_pend_n && !list_ch; i++)
        if (strcmp(xtra_pend_nm[i], M.xtra_nm[i]) != 0) list_ch = true;
    for (int i = 0; i < xtra_pend_n && !list_ch; i++)
        if (xtra_pend_v[i] != M.xtra_v[i]) val_ch = true;
    if (!list_ch && !val_ch) return;

    M.nxtra = xtra_pend_n;
    for (int i = 0; i < xtra_pend_n; i++) {
        strlcpy(M.xtra_nm[i], xtra_pend_nm[i], sizeof(M.xtra_nm[i]));
        xtra_short(M.xtra_sh[i], sizeof(M.xtra_sh[i]), xtra_pend_nm[i]);
        M.xtra_v[i] = xtra_pend_v[i];
    }

    if (list_ch) {
        /* kart/legend duzeni degisti: Temp sayfasini yeniden kur */
        if (pages[PG_TEMP]) {
            bool vis = (cur_page == PG_TEMP);
            lv_obj_del(pages[PG_TEMP]);
            pages[PG_TEMP] = NULL;
            nullify_page(PG_TEMP);
            if (vis) show_page(PG_TEMP);
        }
    } else {
        for (int i = 0; i < M.nxtra; i++) {
            int k = UI_HEAT_N + i;
            if (!t_val[k]) continue;
            char tb[16];
            sens_str(tb, sizeof(tb), k);
            lbl_set(t_val[k], tb);
        }
        temp_rest_refresh();
    }
    home_extra_refresh();
}

/* NVS'ten okunan grafik gizleme maskesi (ui_deck_init'ten ONCE) */
void ui_chart_pref(uint32_t mask) { M.chart_off = mask; }

void ui_set_fan_name(int idx, const char *name) {
    if(idx<0 || idx>=UI_FAN_N || !name || strcmp(M.fan_names[idx],name)==0)return;
    strlcpy(M.fan_names[idx],name,sizeof(M.fan_names[idx]));
    if(idx>=2)lbl_set(h_other_names[idx-2],name);
}
void ui_set_fan(int idx, int pct) {
    if (idx < 0 || idx >= UI_FAN_N) return;
    if (M.fan[idx] == pct) return;
    M.fan[idx] = pct;
    if (idx > UI_FAN_AUX) {
        lbl_fmt(h_other_fans[idx-UI_FAN_PB],"%d%%",pct);
        return;
    }
    lv_obj_t *sl1 = (idx == UI_FAN_PART) ? h_sl_part : h_sl_aux;
    lv_obj_t *sl2 = (idx == UI_FAN_PART) ? t_sl_part : t_sl_aux;
    lv_obj_t *lb1 = (idx == UI_FAN_PART) ? h_lb_part : h_lb_aux;
    lv_obj_t *lb2 = (idx == UI_FAN_PART) ? t_lb_part : t_lb_aux;
    /* kullanici surukluyorsa dokunma */
    if (sl1 && !(lv_obj_has_state(sl1, LV_STATE_PRESSED)))
        lv_slider_set_value(sl1, pct, LV_ANIM_OFF);
    if (sl2 && !(lv_obj_has_state(sl2, LV_STATE_PRESSED)))
        lv_slider_set_value(sl2, pct, LV_ANIM_OFF);
    char b[8];
    snprintf(b, sizeof(b), "%d%%", pct);
    lbl_set(lb1, b);
    lbl_set(lb2, b);
}
void ui_set_pos(float x, float y, float z) {
    if (M.px == x && M.py == y && M.pz == z) return;
    M.px = x; M.py = y; M.pz = z;
    lbl_fmt(m_pos[0], "%.1f", (double)x);
    lbl_fmt(m_pos[1], "%.1f", (double)y);
    lbl_fmt(m_pos[2], "%.2f", (double)z);
    bs_render();
}
void ui_set_zoffset(float z) {
    int um = (int)lroundf(z * 1000.0f);
    if (M.zoff_um == um) return;
    M.zoff_um = um;
    if (m_zoff_lbl) lbl_fmt(m_zoff_lbl, "%+.3f", (double)um / 1000.0);
    if (h_zoff)     lbl_fmt(h_zoff, "%+.3f", (double)um / 1000.0);
    bs_render();
}
void ui_set_led(bool on) {
    M.led_on = on;
    home_led_apply();
    if (cur_page == PG_HUB) hub_render();
}
/* esp_led.py'nin yayinladigi led.* anahtarlari -> HUBS sayfasi.
 * bright < 0 = "henuz veri yok". */
void ui_set_hubled(const char *st, const char *fx, const char *rgb, int bright) {
    bool ch = false;
    if (st  && strcmp(M.hled_st,  st)  != 0) { strlcpy(M.hled_st,  st,  sizeof(M.hled_st));  ch = true; }
    if (fx  && strcmp(M.hled_fx,  fx)  != 0) { strlcpy(M.hled_fx,  fx,  sizeof(M.hled_fx));  ch = true; }
    if (rgb && strcmp(M.hled_rgb, rgb) != 0) { strlcpy(M.hled_rgb, rgb, sizeof(M.hled_rgb)); ch = true; }
    if (bright != M.hled_b) {
        M.hled_b = bright;
        if (bright > 0) M.hled_last_b = bright;
        ch = true;
    }
    if (ch && cur_page == PG_HUB) hub_render();
}
void ui_set_sfs(bool on) {
    M.sfs_on = on;
    if (h_sfs_badge) {
        deck_style_bg_color(h_sfs_badge, on ? C(good) : C(dim), 0);
        deck_style_border_color(h_sfs_badge, on ? C(good) : C(dim), 0);
    }
    if (h_sfs_btn) {   /* demo: acikken buton "on" stilinde */
        deck_style_bg_color(h_sfs_btn, on ? C(sel) : C(card2), 0);
        deck_style_border_color(h_sfs_btn, on ? C(accent) : C(line), 0);
    }
}

/* ---- listeler ---- */
/* UI'da zaten butonu olan / Mainsail'in de gizledigi makrolar */
static bool macro_hidden(const char *n) {
    static const char *hide[] = { "PAUSE", "RESUME", "CANCEL_PRINT",
                                  "M106", "M107" };
    for (unsigned i = 0; i < sizeof(hide) / sizeof(hide[0]); i++)
        if (strcmp(n, hide[i]) == 0) return true;
    return false;
}
void ui_macros_begin(int n) {
    mac_expect = n;
    mac_rx = 0;
    macro_rx_count = 0;
    M.mac_loading = true;
    mac_req_tick = lv_tick_get();   /* akis basladi: bekciyi tazele */
}
void ui_macros_add(const char *name) {
    mac_rx++;
    if (mac_prog && mac_expect > 0)
        lbl_fmt(mac_prog, "%d / %d", mac_rx, mac_expect);
    if (macro_hidden(name)) return;
    if (macro_rx_count >= MAX_MACROS) return;
    strlcpy(macro_rx_names[macro_rx_count], name, sizeof(macro_rx_names[0]));
    macro_rx_count++;
}
void ui_macros_end(void) {
    /* eksik geldiyse (RF paket kaybi) 2 kereye kadar yeniden iste */
    if (mac_rx < mac_expect && mac_retry < 2) {
        mac_retry++;
        req_macros();
        return;
    }
    bool changed=M.nmac!=macro_rx_count;
    if(!changed) for(int i=0;i<M.nmac;++i) if(strcmp(M.macros[i],macro_rx_names[i])) {changed=true;break;}
    if(changed) {memcpy(M.macros,macro_rx_names,macro_rx_count*sizeof(macro_rx_names[0]));M.nmac=macro_rx_count;}
    M.mac_loading = false;
    macflags_apply();   /* NVS'teki favori/gizli isaretlerini eslestir */
    if(changed || mac_prog) macros_render();
}
void ui_files_begin(int n) {
    fil_expect = n;
    fil_rx = 0;
    M.fil_loading = true;
    fil_req_tick = lv_tick_get();
}
void ui_files_add(const char *name) {
    int index=fil_rx++;
    if (fil_prog && fil_expect > 0)
        lbl_fmt(fil_prog, "%d / %d", fil_rx, fil_expect);
    if (index >= MAX_FILES) return;
    strlcpy(file_rx_names[index], name, sizeof(M.files[0]));
}
void ui_files_end(void) {
    if (fil_rx < fil_expect && fil_retry < 2) {
        fil_retry++;
        req_files();
        return;
    }
    int received=fil_rx<MAX_FILES?fil_rx:MAX_FILES;
    bool changed=M.nfil!=received;
    if(!changed) for(int i=0;i<M.nfil;++i) if(strcmp(M.files[i],file_rx_names[i])) {changed=true;break;}
    if(changed) {char (*old)[512]=M.files;M.files=file_rx_names;file_rx_names=old;M.nfil=received;}
    M.fil_loading = false;
    if(changed || fil_prog) files_render();
}

/* ============================ KURULUM ============================ */
static void build_all(void) {
    P = &PALS[(M.theme >= 0 && M.theme < UI_THEME_N) ? M.theme : 1];
    styles_init();

    /* varsayilan LVGL temasi (dropdown listesi vb. icin) — hepsi koyu */
#if LV_USE_THEME_DEFAULT
    lv_display_t *d = lv_display_get_default();
    if (d) lv_theme_default_init(d, C(accent), C(accent2),
                                 true, &lv_font_montserrat_14);
#endif

    scr = lv_scr_act();
    deck_style_bg_color(scr, C(bg), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    content = lv_obj_create(scr);
    lv_obj_set_size(content, 800, 386);   /* demo: topbar 46, nav 48 */
    lv_obj_set_pos(content, 0, 46);
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(content, 0, 0);
    lv_obj_set_style_radius(content, 0, 0);
    lv_obj_set_style_pad_all(content, 0, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    build_topbar();
    build_nav();
    /* sayfalar LAZY kurulur (show_page) — LVGL havuzunu korur */
    build_confirm();
    build_numpad();
    build_speed_popup();
    build_alert();
    build_pinet();
    build_babystep();

    /* toast */
    toast_lbl = lv_label_create(lv_layer_top());
    lv_label_set_long_mode(toast_lbl, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_max_width(toast_lbl, 700, 0);   /* uzun hata sarilsin, tasmasin */
    lv_obj_set_style_text_align(toast_lbl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(toast_lbl, &lv_font_montserrat_12, 0);
    deck_style_text_color(toast_lbl, C(ink), 0);
    /* demo: toast arka plani temadan bagimsiz sabit koyu */
    deck_style_bg_color(toast_lbl, lv_color_hex(0x1c1c22), 0);
    lv_obj_set_style_bg_opa(toast_lbl, LV_OPA_COVER, 0);
    deck_style_border_color(toast_lbl, C(line), 0);
    lv_obj_set_style_border_width(toast_lbl, 1, 0);
    lv_obj_set_style_radius(toast_lbl, 9, 0);
    lv_obj_set_style_pad_hor(toast_lbl, 16, 0);
    lv_obj_set_style_pad_ver(toast_lbl, 8, 0);
    lv_obj_align(toast_lbl, LV_ALIGN_BOTTOM_MID, 0, -60);
    lv_obj_add_flag(toast_lbl, LV_OBJ_FLAG_HIDDEN);

    /* screensaver EN USTTE (her seyi ortmeli) */
    build_saver();

    /* topbar durumunu modelden bas; sayfa iceriklerini builder'lar basar */
    lbl_set(tb_name, M.pname);
    if (tb_name && tb_state) {
        lv_obj_update_layout(tb_name);
        lv_obj_align_to(tb_state, tb_name, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    }
    sig_apply();
    ui_set_state(M.pstate, M.printing, M.paused, M.link);

    show_page(cur_page < PG_N ? cur_page : PG_HOME);
}

static void ui_rebuild(void) {
    if (toast_tm) { lv_timer_del(toast_tm); toast_tm = NULL; }
    if (saver_tm) { lv_timer_del(saver_tm); saver_tm = NULL; }
    sv_bar = sv_slide = sv_slide_lbl = sv_hint = NULL;
    sv_clock = sv_fname = sv_prog = sv_sub = sv_state = NULL;
    for (int i = 0; i < SV_HEAT_N; i++) sv_hc_cur[i] = sv_hc_tgt[i] = NULL;
    for (int i = 0; i < SV_FAN_N; i++)  sv_fc_val[i] = NULL;
    sv_es_btn = sv_es_lbl = tb_es_btn = tb_es_lbl = NULL;
    ov_bs = bs_val = bs_z = NULL;
    for (int i = 0; i < 5; i++) bs_stepb[i] = NULL;
    bs_dir_t[0] = bs_dir_t[1] = bs_dir_st[0] = bs_dir_st[1] = NULL;
    lv_obj_clean(lv_layer_top());
    lv_obj_clean(lv_scr_act());
    /* tum sayfa isaretcileri artik gecersiz: NULL'la (objeler zaten silindi) */
    for (int i = 0; i < PG_N; i++) {
        pages[i] = NULL;
        nullify_page(i);
    }
    build_all();
}

void ui_deck_prefs(int bright_pct, uint16_t scroff_idx, uint16_t dsleep_idx,
                   int theme, int saver_on) {
    if (bright_pct >= 10 && bright_pct <= 100) M.bright = bright_pct;
    M.scroff_idx = scroff_idx;
    M.dsleep_idx = dsleep_idx;
    M.theme = (theme >= 0 && theme < UI_THEME_N) ? theme : 1;
    M.saver_on = saver_on ? 1 : 0;
}
void ui_lock_pref(int lock_on) { M.lock_on = lock_on ? 1 : 0; sv_lock_apply(); }
void ui_invz_pref(int on) { M.invz = on ? 1 : 0; }

/* ==================== YENI SAYFA VERILERI (hub -> UI) ====================
 * queue / system health / endstop / pre-print. Sayfa kurulu degilse sadece
 * model guncellenir; sayfa acilinca render kendisi okur. */
void ui_queue_begin(int n) {
    (void)n;
    M.q_n = 0;
    M.q_loading = true;
}
void ui_queue_add(const char *name, const char *meta) {
    if (M.q_n >= MAX_QUEUE) return;
    strlcpy(M.q_name[M.q_n], name ? name : "", sizeof(M.q_name[0]));
    strlcpy(M.q_meta[M.q_n], meta ? meta : "", sizeof(M.q_meta[0]));
    M.q_n++;
}
void ui_queue_end(int paused, const char *summary) {
    M.q_loading = false;
    M.q_paused = paused ? 1 : 0;
    strlcpy(M.q_sum, summary ? summary : "", sizeof(M.q_sum));
    if (pages[PG_QUEUE]) queue_render();
}
void ui_sys_set(int group, int idx, const char *val) {
    if (!val) return;
    if (group == 0 && idx >= 0 && idx < 5)
        strlcpy(M.hz_pi[idx], val, sizeof(M.hz_pi[0]));
    else if (group == 1 && idx >= 0 && idx < 5)
        strlcpy(M.hz_kl[idx], val, sizeof(M.hz_kl[0]));
    else if (group == 2 && idx >= 0 && idx < 6)
        strlcpy(M.hz_ln[idx], val, sizeof(M.hz_ln[0]));
}
void ui_sys_host(const char *host) {
    if (host) strlcpy(M.hz_host, host, sizeof(M.hz_host));
}

/* Pi ag durumu — ino her donguce 'net.*' anahtarlarini bununla verir.
 * seq degisince veri TAZE sayilir (ayni degerler tekrar yayinlansa bile). */
void ui_pinet_set(const char *st, const char *ssid, const char *ip,
                  const char *sig, const char *seq) {
    if (st)   strlcpy(M.net_st,   st,   sizeof(M.net_st));
    if (ssid) strlcpy(M.net_ssid, ssid, sizeof(M.net_ssid));
    if (ip)   strlcpy(M.net_ip,   ip,   sizeof(M.net_ip));
    if (sig)  strlcpy(M.net_sig,  sig,  sizeof(M.net_sig));
    if (seq && strcmp(M.net_seq, seq) != 0) {
        strlcpy(M.net_seq, seq, sizeof(M.net_seq));
        M.net_ts = lv_tick_get();
        if (!M.net_ts) M.net_ts = 1;
    }
    /* NOT: SSID'de alt cizgi GERCEK olabilir (orn. Guest_Network), o yuzden
     * '_' -> bosluk cevirmesi YAPILMAZ. Adinda BOSLUK olan bir ag ekranda
     * alt cizgiyle gorunur; islevi etkilemez, baglanti Pi'de kayitlidir. */
    if (ov_pinet && !lv_obj_has_flag(ov_pinet, LV_OBJ_FLAG_HIDDEN))
        pinet_render();
    /* Health sayfasindaki OPEN ON PHONE satiri da net.ip'i gosteriyor;
     * sayfa acikken adres degisirse orada da guncellenmesi lazim. */
    if (pages[PG_HEALTH]) health_render();
}
void ui_sys_end(void) {
    if (pages[PG_HEALTH]) health_render();
}
void ui_endstop_set(int idx, const char *val) {
    if (idx >= 0 && idx < 6 && val) strlcpy(M.es_v[idx], val, sizeof(M.es_v[0]));
}
void ui_endstop_end(const char *when) {
    if (when) strlcpy(M.es_when, when, sizeof(M.es_when));
    if (pages[PG_DIAG]) diag_render();
}
void ui_preprint_name(const char *name) {
    if (name) strlcpy(M.pp_name, name, sizeof(M.pp_name));
}
void ui_preprint_set(int idx, const char *val) {
    if (idx >= 0 && idx < 5 && val) strlcpy(M.pp_v[idx], val, sizeof(M.pp_v[0]));
}
void ui_preprint_spool(const char *name, int left_pct) {
    if (name) strlcpy(M.pp_spool, name, sizeof(M.pp_spool));
    M.pp_spool_left = left_pct;
}
void ui_preprint_end(void) {
    /* pre-print sayfasi tek parca kuruluyor; acikken yeniden kur */
    if (cur_page == PG_PREPRINT && pages[PG_PREPRINT]) {
        lv_obj_del(pages[PG_PREPRINT]);
        pages[PG_PREPRINT] = NULL;
        build_preprint();
        lv_obj_clear_flag(pages[PG_PREPRINT], LV_OBJ_FLAG_HIDDEN);
    }
}

/* Liste bekcisi: 4 sn icinde end gelmezse yeniden iste; haklar bitince
 * eldekiyle listeyi bas. (end paketi kaybolursa sonsuz "Loading" olmasin) */
static void list_wd_cb(lv_timer_t *t) {
    (void)t;
    uint32_t now = lv_tick_get();
    if (M.mac_loading && now - mac_req_tick > 4000) {
        if (mac_retry < 2 && M.link) { mac_retry++; req_macros(); }
        else { M.mac_loading = false; macros_render(); }
    }
    if (M.fil_loading && now - fil_req_tick > 4000) {
        if (fil_retry < 2 && M.link) { fil_retry++; req_files(); }
        else { M.fil_loading = false; files_render(); }
    }
    if (M.obj_loading && now - obj_req_tick > 4000) {
        M.obj_loading = false;
        objs_render();
    }
}

bool ui_on_move_page(void) { return cur_page == PG_MOVE; }
float ui_move_step(void) { return M.move_step; }

static void files_window_update(void) {
    if (!fil_list || !file_cells[0].row) return;
    int first=fil_page*5;
    int indices[5]; for(int k=0;k<5;++k) indices[k]=-1;
    int slot=0;
    for(int i=0;i<M.nfil;++i) {
        if(!file_visible(i)) continue;
        if(slot>=first && slot<first+5) indices[slot-first]=i;
        ++slot;
    }
    for(int k=0;k<5;++k) {
        int position=first+k, i=indices[k];
        list_cell_t *cell=&file_cells[k];
        if(i<0) { lv_obj_add_flag(cell->row,LV_OBJ_FLAG_HIDDEN);cell->index=-1;continue; }
        if(cell->index==i && cell->slot==position) continue;
        cell->index=i;cell->slot=position;
        lv_obj_set_pos(cell->row,0,k*62);
        lv_obj_remove_flag(cell->row,LV_OBJ_FLAG_HIDDEN);
        lbl_set(cell->name,M.files[i]);
    }
}
static void macros_window_update(void) {
    if (!mac_list || !macro_cells[0].row) return;
    int first=mac_page*24;
    int indices[24]; for(int k=0;k<24;++k) indices[k]=-1;
    int slot=0;
    for(int i=0;i<M.nmac;++i) {
        if(!mac_visible(i)) continue;
        if(slot>=first && slot<first+24) indices[slot-first]=i;
        ++slot;
    }
    for(int k=0;k<24;++k) {
        int position=first+k, i=indices[k];
        list_cell_t *cell=&macro_cells[k];
        if(i<0) { lv_obj_add_flag(cell->row,LV_OBJ_FLAG_HIDDEN);cell->index=-1;continue; }
        if(cell->index==i && cell->slot==position) continue;
        cell->index=i;cell->slot=position;
        lv_obj_set_pos(cell->row,(k%4)*194,(k/4)*46);
        lv_obj_remove_flag(cell->row,LV_OBJ_FLAG_HIDDEN);
        lbl_set(cell->name,M.macros[i]);
        deck_style_text_color(cell->name,M.mac_hid[i]?C(dim):C(ink),0);
        if(cell->star) { if(M.mac_fav[i]) lv_obj_remove_flag(cell->star,LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(cell->star,LV_OBJ_FLAG_HIDDEN); }
        if(cell->fav) deck_style_bg_color(cell->fav,M.mac_fav[i]?C(sel):C(card2),0);
        if(cell->hide) {
            deck_style_bg_color(cell->hide,M.mac_hid[i]?C(sel):C(card2),0);
            lbl_set(lv_obj_get_child(cell->hide,0),M.mac_hid[i]?LV_SYMBOL_EYE_CLOSE:LV_SYMBOL_EYE_OPEN);
        }
    }
}
static lv_timer_t *perf_timer;
static int perf_mode;
static uint32_t perf_started,perf_step;
static void ui_perf_tick(lv_timer_t *timer) {
    uint32_t elapsed=lv_tick_get()-perf_started;
    lv_display_trigger_activity(NULL);
    if(elapsed>=25000) {
        printf("[ui-test] mode=%d finished\n",perf_mode);
        lv_timer_delete(timer);perf_timer=NULL;return;
    }
    if(elapsed<2000) return;
    if(perf_mode==1 && mac_list && elapsed/600!=perf_step) {
        perf_step=elapsed/600;mac_page=(mac_page+1)%mac_pages;
        macros_page_controls();macros_window_update();
    } else if(perf_mode==2 && fil_list && elapsed/600!=perf_step) {
        perf_step=elapsed/600;fil_page=(fil_page+1)%fil_pages;
        files_page_controls();files_window_update();
    } else if(perf_mode==3 && elapsed/2000!=perf_step) {
        static const int targets[]={PG_HOME,PG_MOVE,PG_TEMP,PG_SET};
        perf_step=elapsed/2000;show_page(targets[perf_step%4]);
    }
}
void ui_perf_test(int mode) {
    if(perf_timer) {lv_timer_delete(perf_timer);perf_timer=NULL;}
    if(mode<=0) {if(mode==-1) show_page(PG_HOME);return;}
    if(ov_saver) lv_obj_add_flag(ov_saver,LV_OBJ_FLAG_HIDDEN);
    lv_display_trigger_activity(NULL);
    perf_mode=mode;perf_started=lv_tick_get();perf_step=0;
    show_page(mode==1?PG_MACRO:mode==2?PG_FILES:PG_HOME);
    perf_timer=lv_timer_create(ui_perf_tick,20,NULL);
    printf("[ui-test] mode=%d started 25s\n",mode);
}
static int audit_bindings(lv_obj_t *obj, const int *index) {
    int errors=0;
    for(uint32_t i=0;i<lv_obj_get_event_count(obj);++i) {
        lv_event_dsc_t *d=lv_obj_get_event_dsc(obj,i);
        lv_event_cb_t cb=lv_event_dsc_get_cb(d);
        if(cb==cb_file_open || cb==cb_file_print || cb==cb_file_del || cb==cb_file_queue_add ||
           cb==cb_macro_run || cb==cb_mac_fav || cb==cb_mac_hide) {
            if(lv_event_dsc_get_user_data(d)!=index) ++errors;
        }
    }
    for(uint32_t i=0;i<lv_obj_get_child_count(obj);++i) errors+=audit_bindings(lv_obj_get_child(obj,i),index);
    return errors;
}
void ui_layout_audit(void) {
    int errors=0,checked=0;
    if(cur_page==PG_FILES && fil_list && !M.fil_loading) {
        int original=fil_page;
        for(int page=0;page<fil_pages;++page) {
            fil_page=page;files_window_update();lv_obj_update_layout(fil_list);
            int visible=0;
            for(int i=0;i<M.nfil;++i) if(file_visible(i)) {
                int slot=visible++-page*5;if(slot<0 || slot>=5) continue;
                list_cell_t *cell=&file_cells[slot];
                if(cell->index!=i || lv_obj_has_flag(cell->row,LV_OBJ_FLAG_HIDDEN)) ++errors;
                if(lv_obj_get_y(cell->row)!=slot*62 || lv_obj_get_height(cell->row)>56) ++errors;
                errors+=audit_bindings(cell->row,&cell->index);++checked;
            }
        }
        fil_page=original;files_page_controls();files_window_update();
        printf("[audit] files records=%d checked=%d pages=%d errors=%d\n",M.nfil,checked,fil_pages,errors);
    } else if(cur_page==PG_MACRO && mac_list && !M.mac_loading) {
        int original=mac_page;
        for(int page=0;page<mac_pages;++page) {
            mac_page=page;macros_window_update();lv_obj_update_layout(mac_list);
            int visible=0;
            for(int i=0;i<M.nmac;++i) if(mac_visible(i)) {
                int slot=visible++-page*24;if(slot<0 || slot>=24) continue;
                list_cell_t *cell=&macro_cells[slot];
                if(cell->index!=i || lv_obj_has_flag(cell->row,LV_OBJ_FLAG_HIDDEN)) ++errors;
                if(lv_obj_get_x(cell->row)!=(slot%4)*194 || lv_obj_get_y(cell->row)!=(slot/4)*46) ++errors;
                errors+=audit_bindings(cell->row,&cell->index);++checked;
            }
        }
        mac_page=original;macros_page_controls();macros_window_update();
        printf("[audit] macros records=%d checked=%d pages=%d errors=%d\n",M.nmac,checked,mac_pages,errors);
    } else printf("[audit] open a loaded Files or Macros page first\n");
    lv_mem_monitor_t memory;lv_mem_monitor(&memory);
    printf("[audit] LVGL free=%lu largest=%lu frag=%u%%\n",(unsigned long)memory.free_size,(unsigned long)memory.free_biggest_size,(unsigned)memory.frag_pct);
}

/* Read-only review: no Yes events and no printer commands are dispatched. */
static int design_hit_audit(lv_obj_t *root) {
    if(lv_obj_has_flag(root,LV_OBJ_FLAG_HIDDEN)) return 0;
    int errors=0;
    for(uint32_t i=0;i<lv_obj_get_event_count(root);++i) {
        lv_event_dsc_t *d=lv_obj_get_event_dsc(root,i);
        lv_event_cb_t cb=lv_event_dsc_get_cb(d);
        if(cb!=cb_home && cb!=cb_ztilt && cb!=cb_jog && cb!=cb_mat && cb!=cb_macro_run) continue;
        lv_area_t area;lv_obj_get_coords(root,&area);
        for(int y=0;y<3;++y) for(int x=0;x<3;++x) {
            lv_point_t pt={area.x1+5+x*(area.x2-area.x1-10)/2,area.y1+5+y*(area.y2-area.y1-10)/2};
            lv_obj_t *hit=lv_indev_search_obj(pages[cur_page],&pt);
            if(hit!=root) {++errors;printf("[design] hit mismatch at %ld,%ld\n",(long)pt.x,(long)pt.y);}
        }
    }
    for(uint32_t i=0;i<lv_obj_get_child_count(root);++i) errors+=design_hit_audit(lv_obj_get_child(root,i));
    return errors;
}
void ui_design_review(int mode) {
    ui_perf_test(0);
    if(ov_saver) lv_obj_add_flag(ov_saver,LV_OBJ_FLAG_HIDDEN);
    cf_no(NULL);
    lv_display_trigger_activity(NULL);
    if(mode==0) show_page(PG_HOME);
    else if(mode==1) show_page(PG_MOVE);
    else if(mode==2) show_page(PG_TEMP);
    else if(mode==3) show_page(PG_MACRO);
    else if(mode==4) { show_page(PG_MOVE);cb_home(NULL); }
    else if(mode==5) { show_page(PG_HOME);home_layout(true); }
    else if(mode==6) { show_page(PG_HOME);home_layout(M.printing||M.paused); }
    else if(mode==7) {
        int errors=0;
        lv_event_cb_t actions[]={cb_home,cb_ztilt,cb_moff,cb_origin,cb_extrude,cb_retract};
        for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);++i) {
            actions[i](NULL);
            if(!cf_action || lv_obj_has_flag(ov_confirm,LV_OBJ_FLAG_HIDDEN)) ++errors;
            void (*expected)(void)=cf_action;
            cf_yes(NULL); /* Old originating touch must not confirm. */
            if(cf_action!=expected) ++errors;
            cf_no(NULL);if(cf_action) ++errors;
        }
        // Exercise the real preset callback with its event data; never confirm.
        lv_obj_t *dummy=lv_obj_create(lv_layer_top());
        lv_obj_add_flag(dummy,LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(dummy,cb_mat,LV_EVENT_CLICKED,(void *)(intptr_t)0);
        lv_obj_send_event(dummy,LV_EVENT_CLICKED,NULL);
        if(cf_action!=mat_confirm || mat_pending!=0) ++errors;
        cf_no(NULL);lv_obj_delete(dummy);
        if(M.nmac) {
            int idx=0;dummy=lv_obj_create(lv_layer_top());lv_obj_add_flag(dummy,LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_event_cb(dummy,cb_macro_run,LV_EVENT_CLICKED,&idx);
            lv_obj_send_event(dummy,LV_EVENT_CLICKED,NULL);
            if(cf_action!=act_macro_run || strcmp(pending_macro,M.macros[0])) ++errors;
            cf_no(NULL);lv_obj_delete(dummy);
        }
        int order[]={PG_HOME,PG_MOVE,PG_TEMP,PG_MACRO};
        for(int i=0;i<4;++i) {
            show_page(order[i]);lv_obj_update_layout(pages[cur_page]);
            errors+=design_hit_audit(pages[cur_page]);
            if(cur_page==PG_MACRO) {
                mac_view=0;macros_render();lv_obj_update_layout(pages[cur_page]);
                errors+=design_hit_audit(pages[cur_page]);
                mac_view=1;macros_render();
            }
        }
        show_page(PG_HOME);
        home_layout(false);lv_obj_update_layout(pages[PG_HOME]);
        for(int i=0;i<5;++i) if(lv_obj_get_y(h_tiles[i])!=56 || lv_obj_get_height(h_tiles[i])!=202) ++errors;
        home_layout(true);lv_obj_update_layout(pages[PG_HOME]);
        for(int i=0;i<5;++i) if(lv_obj_get_y(h_tiles[i])!=168 || lv_obj_get_height(h_tiles[i])!=90) ++errors;
        home_layout(M.printing||M.paused);
        printf("[design] confirmations, hit areas, idle/print layout: errors=%d macros=%d fav_view=%d\n",errors,M.nmac,mac_view);
        for(int i=0;i<M.nxtra;++i) printf("[sensor] %s=%d\n",M.xtra_nm[i],M.xtra_v[i]);
    }
}
void ui_deck_init(void) {
    if(!M.macros) {
#ifdef ESP_PLATFORM
        M.macros=heap_caps_calloc(MAX_MACROS,sizeof(*M.macros),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
        macro_rx_names=heap_caps_calloc(MAX_MACROS,sizeof(*macro_rx_names),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#endif
        if(!M.macros) M.macros=calloc(MAX_MACROS,sizeof(*M.macros));
        if(!macro_rx_names) macro_rx_names=calloc(MAX_MACROS,sizeof(*macro_rx_names));
        LV_ASSERT_MALLOC(M.macros);LV_ASSERT_MALLOC(macro_rx_names);
    }
    if(!M.files) {
#ifdef ESP_PLATFORM
        M.files=heap_caps_calloc(MAX_FILES,sizeof(*M.files),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
        M.files=calloc(MAX_FILES,sizeof(*M.files));
#endif
        if(!M.files) M.files=calloc(MAX_FILES,sizeof(*M.files));
        LV_ASSERT_MALLOC(M.files);
    }
    if(!file_rx_names) {
#ifdef ESP_PLATFORM
        file_rx_names=heap_caps_calloc(MAX_FILES,sizeof(*file_rx_names),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
#else
        file_rx_names=calloc(MAX_FILES,sizeof(*file_rx_names));
#endif
        if(!file_rx_names) file_rx_names=calloc(MAX_FILES,sizeof(*file_rx_names));
        LV_ASSERT_MALLOC(file_rx_names);
    }
    build_all();
    lv_timer_create(list_wd_cb, 1000, NULL);   /* rebuild'den etkilenmez */
    lv_timer_create(pinet_tick_cb, 1000, NULL);/* sadece modal ACIKKEN is yapar */
    if (!chart_tm) chart_tm = lv_timer_create(chart_tick, 10000, NULL);
}

void ui_open_connection(void) { show_page(PG_WIFI); }
