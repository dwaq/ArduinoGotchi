#include <U8g2lib.h>
#include <Wire.h>
#include <EEPROM.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R2, U8X8_PIN_NONE);

#define MOISTURE_PIN  A0
#define BUZZER_PIN    2
#define PIN_BTN_L     12
#define PIN_BTN_M     13
#define PIN_BTN_R     15

#define EEPROM_MAGIC_ADDR  0
#define EEPROM_DRY_ADDR    2
#define EEPROM_WET_ADDR    4
#define EEPROM_MAGIC_0     0xCA
#define EEPROM_MAGIC_1     0xFE

#define THRESHOLD_DRY  30

uint16_t calDry = 620;
uint16_t calWet = 280;

enum State { SETUP_DRY, SETUP_WET, MAIN };
static State appState;
static uint32_t mBtnDownAt = 0;

void saveCalibration() {
    EEPROM.write(EEPROM_MAGIC_ADDR,     EEPROM_MAGIC_0);
    EEPROM.write(EEPROM_MAGIC_ADDR + 1, EEPROM_MAGIC_1);
    EEPROM.write(EEPROM_DRY_ADDR,       calDry >> 8);
    EEPROM.write(EEPROM_DRY_ADDR + 1,   calDry & 0xFF);
    EEPROM.write(EEPROM_WET_ADDR,       calWet >> 8);
    EEPROM.write(EEPROM_WET_ADDR + 1,   calWet & 0xFF);
    EEPROM.commit();
}

static bool waitForPress(uint8_t pin) {
    if (digitalRead(pin) == HIGH) {
        delay(30);
        if (digitalRead(pin) == HIGH) {
            while (digitalRead(pin) == HIGH) { yield(); }
            delay(30);
            return true;
        }
    }
    return false;
}

void drawSetup(const char* title, const char* instruction, int raw) {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_9x18B_tr);
    u8g2.drawStr(0, 18, title);
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(0, 34, instruction);
    u8g2.setCursor(0, 48);
    u8g2.print("Raw: ");
    u8g2.print(raw);
    u8g2.drawStr(0, 62, "[MID] to confirm");
    u8g2.sendBuffer();
}

void setup() {
    Serial.begin(SERIAL_BAUD);
    pinMode(PIN_BTN_L, INPUT);
    pinMode(PIN_BTN_M, INPUT);
    pinMode(PIN_BTN_R, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);

    EEPROM.begin(16);
    u8g2.begin();

    // Hold LEFT at boot to force recalibration (clears bad EEPROM)
    bool forceSetup = (digitalRead(PIN_BTN_L) == HIGH);

    bool valid = EEPROM.read(EEPROM_MAGIC_ADDR)     == EEPROM_MAGIC_0 &&
                 EEPROM.read(EEPROM_MAGIC_ADDR + 1) == EEPROM_MAGIC_1;
    if (valid && !forceSetup) {
        calDry = (EEPROM.read(EEPROM_DRY_ADDR) << 8) | EEPROM.read(EEPROM_DRY_ADDR + 1);
        calWet = (EEPROM.read(EEPROM_WET_ADDR) << 8) | EEPROM.read(EEPROM_WET_ADDR + 1);
        appState = (calDry != calWet) ? MAIN : SETUP_DRY;
    } else {
        appState = SETUP_DRY;
    }
}

void loop() {
    int raw = analogRead(MOISTURE_PIN);

    if (appState == SETUP_DRY) {
        drawSetup("1/2: DRY", "Dry soil or air", raw);
        if (waitForPress(PIN_BTN_M)) {
            calDry = raw;
            appState = SETUP_WET;
        }

    } else if (appState == SETUP_WET) {
        drawSetup("2/2: WET", "Wet soil or water", raw);
        if (waitForPress(PIN_BTN_M)) {
            calWet = raw;
            // ensure dry > wet (sensor is inverted: dry = higher ADC)
            if (calDry < calWet) {
                uint16_t tmp = calDry;
                calDry = calWet;
                calWet = tmp;
            }
            if (calDry == calWet) {
                // bad calibration — show error and restart setup
                u8g2.clearBuffer();
                u8g2.setFont(u8g2_font_9x18B_tr);
                u8g2.drawStr(0, 24, "Values equal!");
                u8g2.setFont(u8g2_font_6x12_tr);
                u8g2.drawStr(0, 42, "Plug in sensor");
                u8g2.drawStr(0, 54, "and try again.");
                u8g2.sendBuffer();
                delay(3000);
                appState = SETUP_DRY;
            } else {
                saveCalibration();
                appState = MAIN;
            }
        }

    } else {
        // Hold MID 2 seconds to recalibrate
        if (digitalRead(PIN_BTN_M) == HIGH) {
            if (mBtnDownAt == 0) mBtnDownAt = millis();
            if (millis() - mBtnDownAt > 2000) {
                while (digitalRead(PIN_BTN_M) == HIGH) { yield(); }
                mBtnDownAt = 0;
                appState = SETUP_DRY;
                return;
            }
        } else {
            mBtnDownAt = 0;
        }

        int moisture = constrain(raw, calWet, calDry);
        moisture = map(moisture, calWet, calDry, 100, 0);

        char buf[6];
        snprintf(buf, sizeof(buf), "%d%%", moisture);

        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_logisoso32_tr);
        int w = u8g2.getStrWidth(buf);
        u8g2.drawStr((128 - w) / 2, 48, buf);
        u8g2.sendBuffer();

        if (moisture < THRESHOLD_DRY) {
            tone(BUZZER_PIN, 1000, 300);
        } else {
            noTone(BUZZER_PIN);
        }
    }

    delay(100);
}
