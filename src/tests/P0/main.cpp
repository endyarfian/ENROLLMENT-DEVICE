#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 oled(HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT, &Wire, -1);
volatile bool wakeEvent = false;
bool oledOK=false, sensorOK=false, sleeping=false;
uint32_t activityMs=0;

// P0-only timeout: turn the OLED off after 2 minutes without activity.
constexpr uint32_t P0_DISPLAY_SLEEP_MS = 2UL * 60UL * 1000UL;

void IRAM_ATTR onWake(){ wakeEvent=true; }
void screen(const char *a,const char *b=""){
  if(!oledOK || sleeping) return;
  oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
  oled.setCursor(0,0); oled.println(a); oled.println(b); oled.display();
}
void activity(){
  activityMs=millis();
  if(sleeping && oledOK){ oled.ssd1306_command(SSD1306_DISPLAYON); sleeping=false; Serial.println("OLED: WAKE"); }
}
void setup(){
  Serial.begin(HardwareConfig::USB_BAUD); delay(500);
  Serial.println("\nP0 HARDWARE BRING-UP");
  Wire.begin(Pins::OLED_SDA,Pins::OLED_SCL);
  oledOK=oled.begin(SSD1306_SWITCHCAPVCC,HardwareConfig::OLED_I2C_ADDRESS);
  if(oledOK) screen("P0 Hardware test","Starting...");
  FingerSerial.begin(HardwareConfig::R503_BAUD,SERIAL_8N1,Pins::R503_RX,Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD); sensorOK=finger.verifyPassword();
  pinMode(Pins::R503_WAKEUP,INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(Pins::R503_WAKEUP),onWake,FALLING);
  Serial.printf("OLED: %s\n",oledOK?"PASS":"FAIL");
  Serial.printf("R503_UART: %s\n",sensorOK?"PASS":"FAIL");
  Serial.println("Touch sensor to test WAKEUP; wait 2 minutes to test OLED sleep.");
  screen(sensorOK?"R503 detected":"R503 not detected","P0 diagnostics");
  activity();
}
void loop(){
  bool touched=false; noInterrupts(); if(wakeEvent){wakeEvent=false;touched=true;} interrupts();
  if(touched){activity();Serial.println("WAKEUP_TOUCH: PASS");screen("Finger detected","WAKEUP PASS");}
  if(oledOK && !sleeping && millis()-activityMs>=P0_DISPLAY_SLEEP_MS){
    oled.ssd1306_command(SSD1306_DISPLAYOFF); sleeping=true; Serial.println("OLED_SLEEP: PASS");
  }
  static uint32_t last=0; if(millis()-last>=5000){last=millis();Serial.printf("P0_STATUS: uptime=%lu oled=%s r503=%s sleeping=%s\n",(unsigned long)millis(),oledOK?"ok":"fail",sensorOK?"ok":"fail",sleeping?"yes":"no");}
  if(Serial.available()){String s=Serial.readStringUntil('\n');s.trim();if(s=="INFO"){activity();Serial.printf("INFO oled=%d r503=%d sleeping=%d\n",oledOK,sensorOK,sleeping);} }
  delay(2);
}
