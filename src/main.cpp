#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_Fingerprint.h>

#include "pin_config.h"

HardwareSerial FingerSerial(1);
Adafruit_Fingerprint finger(&FingerSerial);
Adafruit_SSD1306 display(HardwareConfig::OLED_WIDTH, HardwareConfig::OLED_HEIGHT, &Wire, -1);

volatile bool wakeupEvent = false;
bool oledReady = false;
bool sensorReady = false;
bool displaySleeping = false;
uint32_t lastActivityMs = 0;
String commandBuffer;

void IRAM_ATTR onR503Wakeup() {
    wakeupEvent = true;
}

void markActivity() {
    lastActivityMs = millis();
    if (displaySleeping && oledReady) {
        display.ssd1306_command(SSD1306_DISPLAYON);
        displaySleeping = false;
        Serial.println("DISPLAY: WAKE");
    }
}

void showMessage(const String &line1, const String &line2 = "") {
    if (!oledReady || displaySleeping) return;
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(line1);
    if (line2.length()) display.println(line2);
    display.display();
}

void printHelp() {
    Serial.println("COMMANDS: HELP, INFO, COUNT, CAPTURE");
    Serial.println("CAPTURE performs image capture + temporary buffer conversion only.");
}

void printInfo() {
    Serial.print("INFO: oled=");
    Serial.print(oledReady ? "ok" : "error");
    Serial.print(", r503=");
    Serial.print(sensorReady ? "ok" : "error");
    Serial.print(", display_sleep=");
    Serial.println(displaySleeping ? "yes" : "no");
}

void readTemplateCount() {
    if (!sensorReady) {
        Serial.println("COUNT: ERROR sensor_not_ready");
        return;
    }
    uint8_t result = finger.getTemplateCount();
    if (result == FINGERPRINT_OK) {
        Serial.print("COUNT: ");
        Serial.println(finger.templateCount);
    } else {
        Serial.print("COUNT: ERROR code=");
        Serial.println(result);
    }
}

void captureSample() {
    if (!sensorReady) {
        Serial.println("P1_RESULT: FAIL sensor_not_ready");
        return;
    }

    markActivity();
    showMessage("Place finger", "Capture running");
    Serial.println("CAPTURE: Place finger on R503...");

    uint8_t result = finger.getImage();
    if (result != FINGERPRINT_OK) {
        Serial.print("IMAGE_CAPTURE: FAIL code=");
        Serial.println(result);
        Serial.println("P1_RESULT: FAIL");
        showMessage("Capture failed", "Check finger");
        return;
    }
    Serial.println("IMAGE_CAPTURE: OK");

    // Temporary feature conversion only. No persistent template operation.
    result = finger.image2Tz(1);
    if (result != FINGERPRINT_OK) {
        Serial.print("FEATURE_CONVERSION: FAIL code=");
        Serial.println(result);
        Serial.println("P1_RESULT: FAIL");
        showMessage("Feature failed", "Try again");
        return;
    }

    Serial.println("FEATURE_CONVERSION: OK");
    Serial.println("P1_RESULT: PASS");
    showMessage("Capture OK", "Feature ready");
}

void processCommand(String command) {
    command.trim();
    command.toUpperCase();
    if (!command.length()) return;

    markActivity();
    if (command == "HELP") {
        printHelp();
    } else if (command == "INFO") {
        printInfo();
    } else if (command == "COUNT") {
        readTemplateCount();
    } else if (command == "CAPTURE") {
        captureSample();
    } else {
        Serial.print("ERROR: unknown_command=");
        Serial.println(command);
        printHelp();
    }
}

void pollUsbConsole() {
    while (Serial.available()) {
        char c = static_cast<char>(Serial.read());
        if (c == '\n' || c == '\r') {
            if (commandBuffer.length()) {
                processCommand(commandBuffer);
                commandBuffer = "";
            }
        } else if (commandBuffer.length() < 80) {
            commandBuffer += c;
        } else {
            commandBuffer = "";
            Serial.println("ERROR: command_too_long");
        }
    }
}

void setup() {
    pinMode(Pins::R503_WAKEUP, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(Pins::R503_WAKEUP), onR503Wakeup, FALLING);

    Serial.begin(HardwareConfig::USB_BAUD);
    delay(300);
    Serial.println();
    Serial.println("ENROLMENT DEVICE 1.0 - P0/P1 DIAGNOSTICS");

    Wire.begin(Pins::OLED_SDA, Pins::OLED_SCL);
    oledReady = display.begin(SSD1306_SWITCHCAPVCC, HardwareConfig::OLED_I2C_ADDRESS);
    if (oledReady) {
        display.clearDisplay();
        display.setTextColor(SSD1306_WHITE);
        display.setTextSize(1);
        display.setCursor(0, 0);
        display.println("Enrolment Device");
        display.println("P0/P1 diagnostics");
        display.display();
    } else {
        Serial.println("OLED: ERROR init_failed (check controller/address/wiring)");
    }

    FingerSerial.begin(HardwareConfig::R503_BAUD, SERIAL_8N1, Pins::R503_RX, Pins::R503_TX);
    finger.begin(HardwareConfig::R503_BAUD);
    sensorReady = finger.verifyPassword();

    Serial.print("R503: ");
    Serial.println(sensorReady ? "OK" : "ERROR verify_password_failed");
    if (sensorReady) showMessage("R503 detected", "Ready: HELP");
    else showMessage("R503 not found", "Check UART/power");

    lastActivityMs = millis();
    printInfo();
    printHelp();
}

void loop() {
    pollUsbConsole();

    bool touched = false;
    noInterrupts();
    if (wakeupEvent) {
        wakeupEvent = false;
        touched = true;
    }
    interrupts();

    if (touched) {
        markActivity();
        Serial.println("EVENT: R503_WAKEUP_TOUCH");
        showMessage("Finger detected", "Send CAPTURE");
    }

    if (!displaySleeping && oledReady &&
        millis() - lastActivityMs >= HardwareConfig::DISPLAY_SLEEP_MS) {
        display.ssd1306_command(SSD1306_DISPLAYOFF);
        displaySleeping = true;
        Serial.println("DISPLAY: SLEEP");
    }

    static uint32_t lastStatusMs = 0;
    if (millis() - lastStatusMs >= 5000) {
        lastStatusMs = millis();
        Serial.print("STATUS: uptime=");
        Serial.print(millis());
        Serial.print(" ms, oled=");
        Serial.print(oledReady ? "ok" : "error");
        Serial.print(", r503=");
        Serial.println(sensorReady ? "ok" : "error");
    }
    delay(2);
}
