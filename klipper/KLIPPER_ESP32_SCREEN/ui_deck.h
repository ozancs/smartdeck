/*******************************************************************************
 * ui_deck.h — El yazimi LVGL9 arayuzu (EEZ Studio YOK).
 *
 * 800x480 dark/light tema, 7 sekme: Home, Move, Temp, Macros, Files,
 * Console, Settings (+ Exclude sayfasi ve overlay'ler: numpad, speed
 * popup, confirm popup, toast).
 *
 * Kullanim (KLIPPER_ESP32_SCREEN.ino):
 *   ui_deck_prefs(...);      // NVS'ten okunan tercihleri ver
 *   ui_deck_init();          // arayuzu kur
 *   ...dongude veri setterlari cagir...
 *
 * UI'nin tetikledigi eylemler icin sketch su hook'lari IMPLEMENTE EDER
 * (asagida extern bildirilir): deck_gcode, deck_request, deck_brightness,
 * deck_screen_off_idx, deck_deep_sleep_idx, deck_theme, deck_estop.
 ******************************************************************************/
#ifndef UI_DECK_H
#define UI_DECK_H

#include <lvgl.h>
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- kurulum ---- */
#define UI_THEME_N 16   /* tema sayisi (Settings > Theme listesi) */
#define UI_SPOOL_MAX 12 /* Spoolman makara listesi ust siniri */
#define UI_DECK_VER "3.0-moonraker-dev10"   /* System Health > Firmware satirinda gorunur */
void ui_deck_prefs(int bright_pct, uint16_t scroff_idx, uint16_t dsleep_idx,
                   int theme /*0..14*/, int saver_on);
/* WiFi/baglanti tercihlerini NVS'ten UI modeline ver (init'ten ONCE cagir) */
void ui_wifi_prefs(int conn_mode /*0 espnow,1 wifi*/, const char *ssid,
                   const char *pass, const char *ip, int port);
void ui_deck_init(void);
void ui_open_connection(void);

/* ---- veri setterlari (ino -> UI). Hepsi degisiklik olmadikca dokunmaz. ---- */
void ui_set_link(bool up);
void ui_set_rssi(int dbm, bool valid);   /* GSM tarzi sinyal cubuklari */
/* ESP-NOW v2 radyo anahtari durumu. paired=false ise ekran hub ile hic
 * konusamaz (anahtar yok); fp = kbKeyFingerprint() cikisi, 8 hex karakter
 * ("unpaired" / "compiled" da olabilir). Anahtarin kendisi UI'ya gelmez. */
void ui_set_pair(bool paired, const char *fp);
/* Hub'in kendi canlilik bayragi ('bridge' anahtari). false = hub 30 sn'dir
 * Klipper'dan haber alamiyor, ekrandaki her deger bayat. Topbar durum
 * etiketi "no data" olur; kirmizi alarm gosterilmez (sorun yazicida degil). */
void ui_set_bridge(bool up);
void ui_set_printer_name(const char *name);
/* state: print_stats durumu ("printing","paused","cancelled","complete",
 * "error","standby"...) — Cancelled/Done/Error topbar'da gosterilir */
void ui_set_state(const char *state, bool printing, bool paused, bool link_up);
void ui_set_progress(int pct);                 /* 0..100 */
void ui_set_filename(const char *name);        /* "" -> "No print" */
void ui_set_layer(int cur, int total);
void ui_set_timeleft(const char *txt);         /* "" -> gizle */
void ui_set_speed(int pct);
void ui_set_flow(int pct);

enum { UI_HEAT_NOZZLE = 0, UI_HEAT_BED, UI_HEAT_CHAMBER, UI_HEAT_CHAMBER2,
       UI_HEAT_POWERBAY, UI_HEAT_XYDRV, UI_HEAT_N };
/* has_target=false -> sadece "27°" gosterilir */
void ui_set_heat(int idx, int cur, int target, bool has_target);

/* ---- ek sicaklik sensorleri (printer.cfg'deki serbest
 * [temperature_sensor] nesneleri). Her donguce degil, liste degistiginde
 * cagirmak yeterli; ui_xtra_begin() ... ui_xtra_add() x N ... ui_xtra_end().
 * Ad kisaltmasi (kart/legend etiketi) UI icinde uretilir.               */
#define UI_XTRA_MAX 6
void ui_xtra_begin(void);
void ui_xtra_add(const char *name, float val);
void ui_xtra_end(void);

/* PB (guc bolmesi) ve XY (driver) fanlari sadece screensaver'da gosterilir */
enum { UI_FAN_PART = 0, UI_FAN_AUX, UI_FAN_PB, UI_FAN_XY, UI_FAN_N };
void ui_set_fan_name(int idx, const char *name);
void ui_set_fan(int idx, int pct);             /* 0..100 */

void ui_set_pos(float x, float y, float z);
void ui_set_zoffset(float z);                  /* canli babystep gostergesi */
void ui_set_led(bool on);                      /* kasa ledi rozeti */
/* Settings > HUBS sayfasi: esp_led.py'nin led.* anahtarlari.
 * bright < 0 -> "henuz veri gelmedi" olarak gosterilir. */
void ui_set_hubled(const char *st, const char *fx, const char *rgb, int bright);
void ui_set_sfs(bool on);                      /* SFS rozeti */

/* ---- listeler (hub RPC'den) ---- */
void ui_macros_begin(int n);
void ui_macros_add(const char *name);
void ui_macros_end(void);
void ui_files_begin(int n);
void ui_files_add(const char *name);
void ui_files_end(void);

/* ---- console ---- */
enum { UI_CON_CMD = 0, UI_CON_INFO, UI_CON_ERR };
void ui_console_line(int kind, const char *text);

/* ---- kisa bildirim ---- */
void ui_toast(const char *msg);

/* ---- fiziksel joystick icin sorgular ---- */
bool ui_on_move_page(void);    /* jog sadece Move sayfasinda aktif */
float ui_move_step(void);      /* ekranda secili step (mm) */

/* ---- saat + ekran koruyucu ---- */
void ui_set_clock(const char *hhmm);   /* Moonraker-synchronized local clock (HH:MM) */
void ui_saver_show(void);              /* ino idle zamanlayicisi cagirir */

/* ---- wifi kurulum sayfasi (ino -> UI) ---- */
void ui_wifi_nets_begin(int n);                        /* tarama sonuclari */
void ui_wifi_nets_add(const char *ssid, int rssi, int locked);
void ui_wifi_nets_end(void);
void ui_wifi_test_line(const char *txt);               /* test log satiri  */
void ui_wifi_api_pref(const char *api);                /* NVS'ten API key  */

/* ---- ekran kilidi + makro favori/gizli isaretleri (ino -> UI) ---- */
void ui_lock_pref(int lock_on);
void ui_invz_pref(int on);   /* 1 = bed moves in Z (Invert Z) */
void ui_macflags_prefs(const uint32_t *fav, int nfav,
                       const uint32_t *hid, int nhid);

/* ---- gcode thumbnail (hub RPC 'thumb:<dosya>') ---- */
bool ui_thumb_begin(int w, int h, int chunks);      /* 96x96 RGB565 bekler */
void ui_thumb_chunk(int idx, const uint8_t *data, int len); /* 135B/parca */
bool ui_thumb_end(void);               /* true = tam geldi, gosterildi   */
void ui_thumb_clear(void);

/* ---- exclude object listesi + ustten gorunum (hub RPC 'objs') ---- */
void ui_objs_begin(int n);
void ui_objs_add(int flag, const char *name);  /* 0 normal,1 excluded,2 basiliyor */
void ui_objs_bed(int w, int h);                /* yatak boyutu (mm) */
void ui_objs_poly(int idx, const int16_t *xy, int npts); /* x,y ciftleri, bed mm */
void ui_objs_end(void);

/* ---- print queue (hub RPC 'queue') ---- */
void ui_queue_begin(int n);
void ui_queue_add(const char *name, const char *meta);
void ui_queue_end(int paused, const char *summary);

/* ---- sistem sagligi (hub RPC 'sys') ----
 * group: 0 = Raspberry Pi, 1 = Klipper/MCU, 2 = Link/Screen               */
void ui_sys_set(int group, int idx, const char *val);
void ui_sys_host(const char *host);
void ui_sys_end(void);

/* ---- Pi ag durumu (Health > QR kutusu -> PI NETWORK modali) ----
 * Klipper 'net.*' anahtarlarini yayinlar; ino her donguce buraya aktarir.
 * st: "up"/"down"/"busy", sig: yuzde (sadece rakam), seq: artan sayac. */
void ui_pinet_set(const char *st, const char *ssid, const char *ip,
                  const char *sig, const char *seq);

/* ---- endstop / probe tanilama (hub RPC 'es') ---- */
void ui_endstop_set(int idx, const char *val);  /* 0 x,1 y,2 z,3 probe,4 sfs,5 acc */
void ui_endstop_end(const char *when);

/* ---- pre-print ozeti (hub RPC 'meta:<file>') ---- */
void ui_preprint_name(const char *name);
void ui_preprint_set(int idx, const char *val); /* 0 sure,1 filament,2 katman,
                                                 * 3 sicaklik,4 boyut       */
void ui_preprint_spool(const char *name, int left_pct);
/* --- Spoolman (ozellik 13) --- */
void ui_set_spool_ex(const char *name, int left_pct, int grams, int need_g,
                     uint32_t color);
void ui_set_pp_modified(const char *s);
void ui_spools_begin(int n);
void ui_spools_add(int id, const char *name, int grams, uint32_t color);
void ui_spools_end(int active_id);
void ui_set_need_g(int grams);
void ui_preprint_end(void);

/* =====================================================================
 * HOOK'lar — KLIPPER_ESP32_SCREEN.ino icinde tanimlanir.
 * ===================================================================== */
void ui_design_review(int mode);
extern bool deck_input_press_after(uint32_t when);
extern void deck_gcode(const char *g);          /* gcode'u huba gonder      */
extern void deck_request(const char *what);     /* "macros" | "files"       */
extern void deck_brightness(int pct);           /* 10..100, uygula+kaydet   */
extern void deck_screen_off_idx(uint16_t idx);  /* dropdown index, kaydet   */
extern void deck_deep_sleep_idx(uint16_t idx);
extern void deck_theme(int idx);                /* tema kalici kayit (0..14)*/
extern void deck_saver(int on);                 /* screensaver kalici kayit */
extern bool deck_estop(void);   /* M112 - false: link yok, paket gitmedi     */
extern void deck_conn(int mode);                /* 0 espnow, 1 wifi; kaydet */
extern void deck_wifi_save(const char *ssid, const char *pass,
                           const char *ip, int port);  /* NVS'e yaz        */
extern void deck_wifi_scan(void);               /* async ag taramasi baslat */
extern void deck_wifi_test(void);               /* baglanti testini baslat  */
extern void deck_ota_start(void);   /* WiFi'ye bagla, OTA yukleme sunucusu ac */
extern void deck_wifi_api_save(const char *api);/* Moonraker API key -> NVS */
extern void deck_lock(int on);                  /* slide-to-unlock kalici   */
extern void deck_invz(int on);                  /* Invert Z kalici          */
extern void deck_macflags_save(const uint32_t *fav, int nfav,
                               const uint32_t *hid, int nhid);
extern void deck_chartmask_save(uint32_t mask); /* temp grafik seri gizleme  */

/* NVS'ten okunan grafik gizleme maskesi (ui_deck_init'ten ONCE) */
void ui_chart_pref(uint32_t mask);
void ui_perf_test(int mode);
void ui_layout_audit(void);

#ifdef __cplusplus
}
#endif

#endif /* UI_DECK_H */
