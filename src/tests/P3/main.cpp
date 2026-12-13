#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"
HardwareSerial FingerSerial(1); Adafruit_Fingerprint finger(&FingerSerial); bool ready=false;
void verify(){
 if(!ready){Serial.println("P3_RESULT: FAIL sensor_not_ready");return;}
 Serial.println("P3: Place enrolled finger...");
 uint8_t r;uint32_t t=millis();
 do{r=finger.getImage();if(r==FINGERPRINT_NOFINGER)delay(80);}while(r==FINGERPRINT_NOFINGER && millis()-t<15000);
 if(r!=FINGERPRINT_OK){Serial.printf("IMAGE_FAIL: %u\n",r);Serial.println("P3_RESULT: FAIL");return;}
 r=finger.image2Tz(1);if(r!=FINGERPRINT_OK){Serial.printf("CONVERT_FAIL: %u\n",r);return;}
 r=finger.fingerFastSearch();
 if(r==FINGERPRINT_OK){Serial.printf("MATCH: slot=%u confidence=%u\n",finger.fingerID,finger.confidence);Serial.println("P3_RESULT: PASS");}
 else if(r==FINGERPRINT_NOTFOUND){Serial.println("MATCH: NOT_FOUND");Serial.println("P3_RESULT: NO_MATCH (not a sensor fault)");}
 else{Serial.printf("SEARCH_FAIL: %u\n",r);Serial.println("P3_RESULT: FAIL");}
}
void setup(){Serial.begin(HardwareConfig::USB_BAUD);delay(500);FingerSerial.begin(HardwareConfig::R503_BAUD,SERIAL_8N1,Pins::R503_RX,Pins::R503_TX);finger.begin(HardwareConfig::R503_BAUD);ready=finger.verifyPassword();Serial.println("\nP3 FINGERPRINT VERIFICATION TEST");Serial.printf("R503=%s\n",ready?"OK":"FAIL");Serial.println("Commands: VERIFY | COUNT | HELP. Requires an enrolled template.");}
void loop(){if(!Serial.available())return;String c=Serial.readStringUntil('\n');c.trim();c.toUpperCase();if(c=="HELP")Serial.println("VERIFY | COUNT");else if(c=="VERIFY")verify();else if(c=="COUNT"){uint8_t r=finger.getTemplateCount();if(r==FINGERPRINT_OK)Serial.printf("TEMPLATE_COUNT: %u\n",finger.templateCount);else Serial.printf("COUNT_FAIL: %u\n",r);}else if(c.length())Serial.println("ERROR: unknown_command");}
