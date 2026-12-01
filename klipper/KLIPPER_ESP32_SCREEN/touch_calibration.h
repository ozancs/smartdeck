#pragma once
// Three-point affine calibration plus a fourth-point validation. Matrix is
// stored only after validation; touching the wrong target cannot save it.
static float touch_matrix[6]={1,0,0,0,1,0};
static bool touch_calibrating=false,touch_capture=false;
static int touch_stage=0;static float touch_raw[4][2];
static lv_obj_t *touch_overlay,*touch_target,*touch_caption;
static const int touch_targets[4][2]={{60,60},{740,60},{60,420},{740,420}};
static void touch_calibration_next() {
  lv_obj_set_pos(touch_target,touch_targets[touch_stage][0]-15,touch_targets[touch_stage][1]-15);
  lv_label_set_text(touch_caption,touch_stage==3?"Touch the final target to verify":"Touch and release the target");
}
static void touch_calibration_start() {
  if(touch_calibrating)return;
  touch_calibrating=true;touch_stage=0;touch_capture=false;
  touch_overlay=lv_obj_create(lv_layer_top());lv_obj_set_size(touch_overlay,800,480);lv_obj_set_pos(touch_overlay,0,0);
  lv_obj_remove_flag(touch_overlay,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_style_pad_all(touch_overlay,0,0);
  lv_obj_set_style_bg_color(touch_overlay,lv_color_hex(0x101820),0);lv_obj_set_style_bg_opa(touch_overlay,255,0);
  touch_caption=lv_label_create(touch_overlay);lv_obj_set_style_text_color(touch_caption,lv_color_white(),0);lv_obj_align(touch_caption,LV_ALIGN_CENTER,0,0);
  touch_target=lv_obj_create(touch_overlay);lv_obj_set_size(touch_target,30,30);lv_obj_set_style_radius(touch_target,15,0);
  lv_obj_set_style_bg_color(touch_target,lv_color_hex(0xff8a35),0);touch_calibration_next();
}
static void touch_calibration_update() {
  if(!touch_calibrating || !touch_capture)return;touch_capture=false;
  if(++touch_stage<3){touch_calibration_next();return;}
  if(touch_stage==3) {
    float x1=touch_raw[0][0],y1=touch_raw[0][1],x2=touch_raw[1][0],y2=touch_raw[1][1],x3=touch_raw[2][0],y3=touch_raw[2][1];
    float det=(x2-x1)*(y3-y1)-(x3-x1)*(y2-y1);
    if(fabsf(det)<10000){touch_stage=0;touch_calibration_next();return;}
    touch_matrix[0]=680*(y3-y1)/det;touch_matrix[1]=-680*(x3-x1)/det;touch_matrix[2]=60-touch_matrix[0]*x1-touch_matrix[1]*y1;
    touch_matrix[3]=-360*(y2-y1)/det;touch_matrix[4]=360*(x2-x1)/det;touch_matrix[5]=60-touch_matrix[3]*x1-touch_matrix[4]*y1;
    touch_calibration_next();return;
  }
  float x=touch_raw[3][0],y=touch_raw[3][1];
  float dx=touch_matrix[0]*x+touch_matrix[1]*y+touch_matrix[2]-740;
  float dy=touch_matrix[3]*x+touch_matrix[4]*y+touch_matrix[5]-420;
  if(dx*dx+dy*dy>30*30){touch_stage=0;touch_calibration_next();return;}
  prefs.putBytes("touch",touch_matrix,sizeof(touch_matrix));prefs.putString("touch_board",DECK_BOARD_ID);
  esp_lcd_rgb_panel_restart(deck_panel);
  touch_calibrating=false;lv_obj_delete(touch_overlay);touch_overlay=nullptr;
  ui_open_connection();
}
