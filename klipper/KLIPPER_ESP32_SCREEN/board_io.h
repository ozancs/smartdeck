#pragma once
#include <Wire.h>
#include <freertos/semphr.h>
static SemaphoreHandle_t deck_i2c_mutex;
static void deck_i2c_lock(){xSemaphoreTake(deck_i2c_mutex,portMAX_DELAY);}
static void deck_i2c_unlock(){xSemaphoreGive(deck_i2c_mutex);}
#ifdef DECK_WAVE
static uint8_t deck_wave_outputs=bit(1)|bit(3);
static void deck_wave_write(uint8_t addr,uint8_t value){Wire.beginTransmission(addr);Wire.write(value);Wire.endTransmission();}
#endif
static void deck_board_begin(){
  deck_i2c_mutex=xSemaphoreCreateMutex();assert(deck_i2c_mutex);
#ifdef DECK_WAVE
  Wire.begin(TOUCH_SDA,TOUCH_SCL,400000);pinMode(4,OUTPUT);digitalWrite(4,LOW);
  deck_wave_write(0x38,0);deck_wave_write(0x24,1);delay(100);
  deck_wave_write(0x38,deck_wave_outputs);delay(200);pinMode(4,INPUT);
#else
  pinMode(GFX_BL,OUTPUT);digitalWrite(GFX_BL,LOW);
#endif
}
static bool deck_pwm_attached=false;
static void deck_backlight_attach(){
#ifndef DECK_WAVE
  deck_pwm_attached=ledcAttach(GFX_BL,BL_PWM_FREQ,BL_PWM_RESOLUTION);
  if(!deck_pwm_attached)digitalWrite(GFX_BL,HIGH);
#endif
}
static void deck_backlight_write(int duty){
#ifdef DECK_WAVE
  uint8_t next=deck_wave_outputs;bitWrite(next,2,duty>0);
  if(next!=deck_wave_outputs){deck_i2c_lock();deck_wave_outputs=next;deck_wave_write(0x38,next);deck_i2c_unlock();}
#else
  if(deck_pwm_attached)ledcWrite(GFX_BL,(uint32_t)duty*((1U<<BL_PWM_RESOLUTION)-1)/255);
  else digitalWrite(GFX_BL,duty>0?HIGH:LOW);
#endif
}
