#include <U8g2lib.h>
#include <Wire.h>

// SSD1306 128x64 OLED — same display as the Tamagotchi board
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R2, U8X8_PIN_NONE);

#define MOISTURE_PIN  A0
#define BUZZER_PIN    2   // GPIO2, same as Tamagotchi Kit A

// Calibration for 3.3V supply — tune these by watching serial output:
//   put sensor in air (dry)  → note raw value → set MOISTURE_DRY
//   put sensor in water (wet) → note raw value → set MOISTURE_WET
// Sensor output is inverse: dry = higher ADC, wet = lower ADC
#define MOISTURE_DRY  620
#define MOISTURE_WET  280

#define THRESHOLD_DRY  30   // below this % = too dry
#define THRESHOLD_WET  60   // above this % = too wet

void drawSadFace() {
    u8g2.setDrawColor(1);
    u8g2.drawCircle(96, 36, 15);
    // X eyes
    u8g2.drawLine(89, 28, 93, 35);
    u8g2.drawLine(89, 35, 93, 28);
    u8g2.drawLine(101, 28, 105, 35);
    u8g2.drawLine(101, 35, 105, 28);
    // Frown
    u8g2.drawLine(90, 46, 92, 44);
    u8g2.drawLine(92, 44, 100, 44);
    u8g2.drawLine(100, 44, 102, 46);
}

void drawHappyFace() {
    u8g2.setDrawColor(1);
    u8g2.drawCircle(96, 36, 15);
    // Dot eyes
    u8g2.drawEllipse(90, 32, 3, 2);
    u8g2.drawEllipse(102, 32, 3, 2);
    // Smile — approximate arc with line segments
    for (int i = 0; i < 10; i++) {
        float a1 = (20.0f + i * 14.0f) * 3.14159f / 180.0f;
        float a2 = (20.0f + (i + 1) * 14.0f) * 3.14159f / 180.0f;
        u8g2.drawLine(
            (int)(96 + 6 * cos(a1)), (int)(43 + 6 * sin(a1)),
            (int)(96 + 6 * cos(a2)), (int)(43 + 6 * sin(a2))
        );
    }
}

void drawScaredFace() {
    u8g2.setDrawColor(1);
    u8g2.drawCircle(96, 36, 15);
    // Wide disc eyes
    u8g2.drawDisc(90, 32, 3);
    u8g2.drawDisc(102, 32, 3);
    // Open-mouth O
    u8g2.drawEllipse(96, 44, 3, 4);
}

void setup() {
    Serial.begin(SERIAL_BAUD);
    pinMode(BUZZER_PIN, OUTPUT);
    digitalWrite(BUZZER_PIN, LOW);
    u8g2.begin();
}

void loop() {
    int raw = analogRead(MOISTURE_PIN);
    Serial.print("Raw A0: ");
    Serial.println(raw);

    int moisture = constrain(raw, MOISTURE_WET, MOISTURE_DRY);
    moisture = map(moisture, MOISTURE_WET, MOISTURE_DRY, 100, 0);

    Serial.print("Moisture: ");
    Serial.print(moisture);
    Serial.println("%");

    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_9x18_tr);
    u8g2.setCursor(0, 18);
    u8g2.print("Moisture:");
    u8g2.setCursor(0, 36);
    u8g2.print(moisture);
    u8g2.print(" %");

    if (moisture < THRESHOLD_DRY) {
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(0, 46, "Too Dry!");
        u8g2.drawStr(0, 55, "Water me,");
        u8g2.drawStr(0, 64, "or I'll die!");
        drawSadFace();
        tone(BUZZER_PIN, 1000, 300);
    } else if (moisture <= THRESHOLD_WET) {
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(0, 46, "Optimal!");
        u8g2.drawStr(0, 55, "Thank you,");
        u8g2.drawStr(0, 64, "Plant Parent");
        drawHappyFace();
        noTone(BUZZER_PIN);
    } else {
        u8g2.setFont(u8g2_font_6x12_tr);
        u8g2.drawStr(0, 46, "Too Wet!");
        u8g2.drawStr(0, 55, "Let me dry,");
        u8g2.drawStr(0, 64, "or I'll die");
        drawScaredFace();
        noTone(BUZZER_PIN);
    }

    u8g2.sendBuffer();
    delay(200);
}
