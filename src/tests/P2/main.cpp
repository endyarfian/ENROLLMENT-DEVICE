#include <Arduino.h>
#include <Adafruit_Fingerprint.h>
#include "pin_config.h"
HardwareSerial FingerSerial(1); Adafruit_Fingerprint finger(&FingerSerial);
bool ready=false; uint16_t sensorCapacity=0;
uint8_t waitImage(const char* prompt){
  Serial.println(prompt);
  uint32_t start=millis();
  while(millis()-start<15000){uint8_t r=finger.getImage();if(r==FINGERPRINT_OK)return r;if(r!=FINGERPRINT_NOFINGER){Serial.printf("IMAGE_ERROR: %u\n",r);return r;}delay(100);}
  Serial.println("IMAGE_TIMEOUT");return 0xFF;
}
void enrollAt(uint16_t slot){
  if(!ready){Serial.println("P2_RESULT: FAIL sensor_not_ready");return;}
  if(slot<1 || slot>sensorCapacity){Serial.printf("ERROR: slot_out_of_range valid=1..%u\n",sensorCapacity);return;}
  Serial.println("WARNING: this test writes ONE new template to the requested slot.");
  uint8_t r=finger.loadModel(slot);
  if(r==FINGERPRINT_OK){Serial.println("ABORT: SLOT_OCCUPIED; no data changed");return;}
  if(r!=FINGERPRINT_NOTFOUND){Serial.printf("ABORT: SLOT_CHECK_ERROR code=%u; no write attempted\n",r);return;}
  if(waitImage("P2: Place finger (1/2)")!=FINGERPRINT_OK)return;
  r=finger.image2Tz(1);if(r!=FINGERPRINT_OK){Serial.printf("CONVERT_1_FAIL: %u\n",r);return;}
  Serial.println("Lift finger completely...");delay(1800);
  if(waitImage("P2: Place SAME finger again (2/2)")!=FINGERPRINT_OK)return;
  r=finger.image2Tz(2);if(r!=FINGERPRINT_OK){Serial.printf("CONVERT_2_FAIL: %u\n",r);return;}
  r=finger.createModel();if(r!=FINGERPRINT_OK){Serial.printf("CREATE_MODEL_FAIL: %u\n",r);return;}
  r=finger.storeModel(slot);
  if(r==FINGERPRINT_OK)Serial.printf("P2_RESULT: PASS stored_slot=%u\n",slot);
  else Serial.printf("P2_RESULT: FAIL store_code=%u\n",r);
}
void setup(){Serial.begin(HardwareConfig::USB_BAUD);delay(500);FingerSerial.begin(HardwareConfig::R503_BAUD,SERIAL_8N1,Pins::R503_RX,Pins::R503_TX);finger.begin(HardwareConfig::R503_BAUD);ready=finger.verifyPassword();if(ready && finger.getParameters()==FINGERPRINT_OK)sensorCapacity=finger.capacity;else ready=false;Serial.println("\nP2 LOCAL ENROLLMENT TEST");Serial.printf("R503=%s capacity=%u\n",ready?"OK":"FAIL",sensorCapacity);Serial.println("Command: ENROLL <slot> | COUNT | HELP");Serial.println("Use only a confirmed EMPTY slot. This test does not delete templates.");}
void loop(){if(!Serial.available())return;String c=Serial.readStringUntil('\n');c.trim();String u=c;u.toUpperCase();if(u=="HELP")Serial.println("ENROLL <slot> | COUNT");else if(u=="COUNT"){uint8_t r=finger.getTemplateCount();if(r==FINGERPRINT_OK)Serial.printf("TEMPLATE_COUNT: %u\n",finger.templateCount);else Serial.printf("COUNT_FAIL: %u\n",r);}else if(u.startsWith("ENROLL ")){uint16_t slot=(uint16_t)u.substring(7).toInt();enrollAt(slot);}else if(u.length())Serial.println("ERROR: unknown_command");}
