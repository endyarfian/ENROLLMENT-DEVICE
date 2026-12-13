#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"
HardwareSerial FingerSerial(1); Adafruit_Fingerprint finger(&FingerSerial); bool ready=false; String line;
void reply(const char*s){Serial.print("ENROLL/1 ");Serial.println(s);}
void handle(String s){
 s.trim(); if(!s.startsWith("ENROLL/1 "))return;
 String c=s.substring(9);c.trim();String u=c;u.toUpperCase();
 if(u=="PING")reply("PONG");
 else if(u=="INFO"){Serial.printf("ENROLL/1 INFO oled=not_tested r503=%s protocol=1\n",ready?"ready":"error");}
 else if(u=="COUNT"){uint8_t r=finger.getTemplateCount();if(r==FINGERPRINT_OK)Serial.printf("ENROLL/1 COUNT value=%u\n",finger.templateCount);else Serial.printf("ENROLL/1 ERROR code=%u\n",r);}
 else if(u=="CAPTURE"){
   if(!ready){reply("ERROR sensor_not_ready");return;}
   reply("EVENT place_finger");uint32_t t=millis();uint8_t r;
   do{r=finger.getImage();if(r==FINGERPRINT_NOFINGER)delay(80);}while(r==FINGERPRINT_NOFINGER&&millis()-t<15000);
   if(r!=FINGERPRINT_OK){Serial.printf("ENROLL/1 CAPTURE_FAIL code=%u\n",r);return;}
   r=finger.image2Tz(1);if(r==FINGERPRINT_OK)reply("CAPTURE_OK temporary=true");else Serial.printf("ENROLL/1 CONVERT_FAIL code=%u\n",r);
 }
 else reply("ERROR unknown_command");
}
void setup(){
  Serial.begin(HardwareConfig::USB_BAUD);

  // Match P3's proven native USB CDC startup sequence.
  const uint32_t serialWaitStart = millis();
  while (!Serial && millis() - serialWaitStart < 8000UL) {
    delay(10);
  }
  delay(150);

  Serial.println();
  Serial.println("P4 USB SERIAL PROTOCOL TEST");
  Serial.println("USB_SERIAL: READY");

  FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1,
                     Pins::R503_RX, Pins::R503_TX);
  finger.begin(HardwareConfig::R503_BAUD);
  ready = finger.verifyPassword();

  Serial.printf("R503: %s\\n", ready ? "OK" : "FAIL");
  Serial.println("ENROLL/1 READY version=1.0 stage=P4");
  Serial.println("Commands: ENROLL/1 PING | INFO | COUNT | CAPTURE");
}
void loop(){while(Serial.available()){char c=(char)Serial.read();if(c=='\n'||c=='\r'){if(line.length()){handle(line);line="";}}else if(line.length()<120)line+=c;else{line="";reply("ERROR line_too_long");}}}
