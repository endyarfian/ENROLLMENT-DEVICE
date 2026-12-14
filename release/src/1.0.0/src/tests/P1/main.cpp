#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"
HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 oled(HardwareConfig::OLED_WIDTH,HardwareConfig::OLED_HEIGHT,&Wire,-1);
bool oledOK=false,sensorOK=false;
void screen(const char*a,const char*b=""){if(!oledOK)return;oled.clearDisplay();oled.setTextColor(SSD1306_WHITE);oled.setTextSize(1);oled.setCursor(0,0);oled.println(a);oled.println(b);oled.display();}
void capture(){
  if(!sensorOK){Serial.println("P1_RESULT: FAIL sensor_not_ready");return;}
  screen("Place same finger","Capture sample");
  Serial.println("CAPTURE: Place finger...");
  uint8_t r=finger.getImage();
  if(r!=FINGERPRINT_OK){Serial.printf("IMAGE_CAPTURE: FAIL code=%u\n",r);Serial.println("P1_RESULT: FAIL");return;}
  Serial.println("IMAGE_CAPTURE: OK");
  r=finger.image2Tz(1);
  if(r!=FINGERPRINT_OK){Serial.printf("FEATURE_CONVERSION: FAIL code=%u\n",r);Serial.println("P1_RESULT: FAIL");return;}
  Serial.println("FEATURE_CONVERSION: OK");
  Serial.println("P1_RESULT: PASS (temporary buffer only)");
  screen("Capture PASS","Lift finger");
}
void setup(){
  Serial.begin(HardwareConfig::USB_BAUD);delay(500);Wire.begin(Pins::OLED_SDA,Pins::OLED_SCL);
  oledOK=oled.begin(SSD1306_SWITCHCAPVCC,HardwareConfig::OLED_I2C_ADDRESS);
  FingerSerial.begin(HardwareConfig::R503_BAUD,SERIAL_8N1,Pins::R503_RX,Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);sensorOK=finger.verifyPassword();
  Serial.println("\nP1 READ-ONLY CAPTURE TEST");Serial.printf("OLED=%s R503=%s\n",oledOK?"OK":"FAIL",sensorOK?"OK":"FAIL");
  Serial.println("Commands: INFO, COUNT, CAPTURE, HELP");
  screen("P1 Capture test","Ready");
}
void loop(){
  if(!Serial.available())return;String c=Serial.readStringUntil('\n');c.trim();c.toUpperCase();
  if(c=="HELP")Serial.println("INFO | COUNT | CAPTURE");
  else if(c=="INFO")Serial.printf("INFO oled=%d r503=%d\n",oledOK,sensorOK);
  else if(c=="COUNT"){if(finger.getTemplateCount()==FINGERPRINT_OK)Serial.printf("TEMPLATE_COUNT: %u\n",finger.templateCount);else Serial.println("COUNT: ERROR");}
  else if(c=="CAPTURE")capture();
  else if(c.length())Serial.println("ERROR: unknown_command");
}
