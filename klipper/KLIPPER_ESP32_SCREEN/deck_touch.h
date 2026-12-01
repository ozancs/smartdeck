#pragma once
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>
struct DeckTouchSample { uint32_t at, press_at; uint16_t x,y; bool down, cancel; };
static QueueHandle_t deck_touch_queue;
static TaskHandle_t deck_touch_task_handle;
static uint32_t deck_touch_press_at;
static bool deck_touch_cancelled;
static volatile uint32_t deck_touch_samples, deck_touch_overflows;
static void deck_touch_task(void *);
// GT911: an empty/not-ready mailbox is NOT a finger-release event.
static uint8_t deck_touch_addr = 0x5d;
static bool deck_touch_read_regs(uint16_t reg, uint8_t *dst, size_t n) {
  deck_i2c_lock();
  Wire.beginTransmission(deck_touch_addr); Wire.write(reg >> 8); Wire.write(reg & 255);
  bool ok=Wire.endTransmission(false)==0 && Wire.requestFrom(deck_touch_addr,n)==n;
  if(ok)for(size_t i=0;i<n;++i)dst[i]=Wire.read();
  deck_i2c_unlock();return ok;
}
static bool deck_touch_begin() {
  Wire.begin(TOUCH_SDA, TOUCH_SCL, 400000);
  Wire.setTimeOut(10);
  if(TOUCH_INT>=0){pinMode(TOUCH_INT,OUTPUT);digitalWrite(TOUCH_INT,LOW);}
  if(TOUCH_RST>=0){pinMode(TOUCH_RST,OUTPUT);digitalWrite(TOUCH_RST,LOW);delay(10);digitalWrite(TOUCH_RST,HIGH);delay(55);}
  if(TOUCH_INT>=0)pinMode(TOUCH_INT,INPUT);delay(50);
  uint8_t id[4];
  if (!deck_touch_read_regs(0x8140,id,4)) {
    deck_touch_addr=0x14;
    if (!deck_touch_read_regs(0x8140,id,4)) { Serial.println("[touch] GT911 unavailable"); return false; }
  }
  deck_touch_queue=xQueueCreate(64,sizeof(DeckTouchSample));
  if (!deck_touch_queue || xTaskCreatePinnedToCore(deck_touch_task,"touch",3072,NULL,2,&deck_touch_task_handle,0)!=pdPASS) {
    Serial.println("[touch] sampler allocation failed");return false;
  }
  Serial.printf("[touch] GT911 address=0x%02x I2C=400kHz; independent 5ms sampler, 64-event queue\n",deck_touch_addr);
  return true;
}
static void deck_touch_task(void *) {
  DeckTouchSample sample={},previous={};
  static uint32_t last_good=0;
  bool overflow_hold=false;
  for (;;) {
  vTaskDelay(pdMS_TO_TICKS(5));
  uint8_t status=0;
  if (!deck_touch_read_regs(0x814e,&status,1)) {
    if(millis()-last_good<=150 || !sample.down) continue;
    sample.down=false;
  } else {
    if (!(status&0x80)) continue;
    uint8_t count=status&15;
    uint8_t point[8];
    if(count>5 || (count && !deck_touch_read_regs(0x8150,point,sizeof(point)))) continue;
    deck_i2c_lock();Wire.beginTransmission(deck_touch_addr);Wire.write(0x81);Wire.write(0x4e);Wire.write(0);Wire.endTransmission();deck_i2c_unlock();
    last_good=millis();sample.down=count>0;
    if(count) {
      uint16_t x=point[0]|(point[1]<<8),y=point[2]|(point[3]<<8);
#if !defined(EKRAN_7INCH)
      // TAMC ROTATION_INVERTED on Guition is raw X/Y; no caller inversions.
      sample.x=min(x,(uint16_t)(PANEL_WIDTH-1));
      sample.y=min(y,(uint16_t)(PANEL_HEIGHT-1));
#else
      sample.x=SCREEN_WIDTH-1-min(x,(uint16_t)(PANEL_WIDTH-1));
      sample.y=SCREEN_HEIGHT-1-min(y,(uint16_t)(PANEL_HEIGHT-1));
#endif
    }
  }
  sample.at=millis();
  if(sample.down && !previous.down) sample.press_at=sample.at;
  if(overflow_hold) { if(!sample.down) overflow_hold=false;previous=sample;continue; }
  bool edge=sample.down!=previous.down;
  bool moved=sample.down && (abs((int)sample.x-previous.x)>=2 || abs((int)sample.y-previous.y)>=2);
  if(!edge && !moved) continue;
  if(xQueueSend(deck_touch_queue,&sample,0)!=pdTRUE) {
    // Fail closed: cancel the gesture rather than replay incomplete presses.
    ++deck_touch_overflows;xQueueReset(deck_touch_queue);
    DeckTouchSample released=sample;released.down=false;released.cancel=true;
    xQueueSend(deck_touch_queue,&released,0);overflow_hold=sample.down;
  } else ++deck_touch_samples;
  previous=sample;
  }
}
static bool deck_touch_read(TAMC_GT911 &tp) {
  DeckTouchSample sample;
  deck_touch_cancelled=false;
  if(!deck_touch_queue) {tp.isTouched=false;tp.touches=0;return false;}
  if(xQueueReceive(deck_touch_queue,&sample,0)==pdTRUE) {
    if(millis()-sample.at>1500) {tp.isTouched=false;tp.touches=0;deck_touch_cancelled=true;}
    else {
      deck_touch_cancelled=sample.cancel;
      tp.isTouched=sample.down;tp.touches=sample.down?1:0;
      tp.points[0].x=sample.x;tp.points[0].y=sample.y;
      deck_touch_press_at=sample.press_at;
    }
  }
  return uxQueueMessagesWaiting(deck_touch_queue)>0;
}
