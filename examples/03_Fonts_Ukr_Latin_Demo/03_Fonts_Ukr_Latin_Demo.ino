#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "ESP32_HUB75_Matrix.h"

// ==============================================================
// 1. Конфігурація підключення HUB75 до ESP32 (Ваші піни)
// ==============================================================
#define PIN_A     23
#define PIN_B     19
#define PIN_C     5
#define PIN_D     17
#define PIN_CLK   16
#define PIN_LAT    4
#define PIN_OE    15

// Дані RGB: R1, G1, B1, R2, G2, B2
uint8_t rgbpins[6] = {25, 26, 27, 14, 12, 13};

// Розміри каскаду: 3 панелі 64x32 -> 192x32
#define PANEL_WIDTH   64
#define PANEL_HEIGHT  32
#define CHAIN_LENGTH  3

#define BRIGHT 85

// Ініціалізація класу VKMatrix
ESP32_HUB75_Matrix matrix(PIN_A, PIN_B, PIN_C, PIN_D,
                PIN_CLK, PIN_LAT, PIN_OE,
                true,
                PANEL_WIDTH, PANEL_HEIGHT,
                CHAIN_LENGTH,
                rgbpins);

uint16_t c_red, c_green, c_blue, c_white, c_yellow, c_cyan, c_magenta, c_orange;

void initColors() {
    c_red     = matrix.Color888(BRIGHT, 0, 0);
    c_green   = matrix.Color888(0, BRIGHT, 0);
    c_blue    = matrix.Color888(0, 0, BRIGHT);
    c_white   = matrix.Color888(BRIGHT, BRIGHT, BRIGHT);
    c_yellow  = matrix.Color888(BRIGHT, BRIGHT, 0);
    c_cyan    = matrix.Color888(0, BRIGHT, BRIGHT);
    c_magenta = matrix.Color888(BRIGHT, 0, BRIGHT);
    c_orange  = matrix.Color888(BRIGHT, BRIGHT / 2, 0);
}

uint8_t current_demo = 1;
const uint8_t TOTAL_DEMOS = 4;
uint32_t demo_timer = 0;
bool auto_mode = true;

void demo1_SmallFont() {
    matrix.setLowerHalfOffset(0);
    matrix.setFont(HUB75_FONT_SMALL);
    matrix.setTextWrap(false);

    // Рядок 1 (Y = 0)
    matrix.setCursor(4, 0);
    matrix.setTextColor(c_yellow);
    matrix.print("ПРИВІТ СВІТ! УКРАЇНА (Small 6x8)");

    // Рядок 2 (Y = 8)
    matrix.setCursor(4, 8);
    matrix.setTextColor(c_cyan);
    matrix.print("Температура: +24" HUB75_SYM_DEGREE "C  Вологість: 58%");

    // Рядок 3 (Y = 16)
    matrix.setCursor(4, 16);
    matrix.setTextColor(c_green);
    matrix.print("Напруга АКБ: 14.2V  Швидкість: 90");

    // Рядок 4 (Y = 24)
    matrix.setCursor(4, 24);
    matrix.setTextColor(c_magenta);
    matrix.print("Значки: " HUB75_SYM_ARROW_L " " HUB75_SYM_ARROW_R " " HUB75_SYM_ARROW_UP " " HUB75_SYM_ARROW_DOWN " " HUB75_SYM_DROP " " HUB75_SYM_THERMO " " HUB75_SYM_LIGHTNING " " HUB75_SYM_SMILEY " " HUB75_SYM_HEART " " HUB75_SYM_STAR);
}

void demo2_MediumFont() {
    matrix.setLowerHalfOffset(0);
    matrix.setFont(HUB75_FONT_MEDIUM);
    matrix.setTextWrap(false);

    // Рядок 1 (Y = 0): 16 пікселів
    matrix.setCursor(4, 0);
    matrix.setTextColor(c_orange);
    matrix.print("СТОП-СИГНАЛ +22" HUB75_SYM_DEGREE "C");

    // Рядок 2 (Y = 16): 16 пікселів
    matrix.setCursor(4, 16);
    matrix.setTextColor(c_cyan);
    matrix.print("ВОЛОГІСТЬ 65% " HUB75_SYM_DROP " " HUB75_SYM_LIGHTNING " " HUB75_SYM_SMILEY);
}

void demo3_LargeFont() {
    matrix.setLowerHalfOffset(0);
    static uint8_t word_idx = 0;
    static uint32_t word_timer = 0;

    const char *words[] = {
        "СТОП!",
        "ДЯКУЮ! " HUB75_SYM_SMILEY,
        "+25" HUB75_SYM_DEGREE "C " HUB75_SYM_THERMO,
        "70% " HUB75_SYM_DROP,
        "УКРАЇНА",
        "LADA 2107"
    };
    const uint16_t colors[] = {c_red, c_green, c_yellow, c_cyan, c_yellow, c_white};
    const uint8_t count = sizeof(words) / sizeof(words[0]);

    if (millis() - word_timer > 2000) {
        word_timer = millis();
        word_idx = (word_idx + 1) % count;
    }

    matrix.setFont(HUB75_FONT_LARGE);
    matrix.setTextWrap(false);

    // Центрування напису по горизонталі
    int16_t text_w = matrix.getTextWidth(words[word_idx]);
    int16_t x = (matrix.width() - text_w) / 2;
    if (x < 2) x = 2;

    matrix.setCursor(x, 4); // Центрування по висоті (24px шрифт у 32px екрані)
    matrix.setTextColor(colors[word_idx]);
    matrix.print(words[word_idx]);
}

void demo4_RunningText() {
    matrix.setLowerHalfOffset(1); // Зміщення 1 піксель для швидкого бігучого рядка
    static int16_t scroll_x = matrix.width();
    const char text[] = "VK Matrix HUB75 * Українська мова: І, Ї, Є, Ґ * Температура: +25" HUB75_SYM_DEGREE "C * Вологість: 60% " HUB75_SYM_DROP " * ДЯКУЮ " HUB75_SYM_SMILEY;

    matrix.setFont(HUB75_FONT_MEDIUM);
    matrix.setTextWrap(false);

    int16_t total_w = matrix.getTextWidth(text);

    matrix.drawFastHLine(0, 0, matrix.width(), c_blue);
    matrix.drawFastHLine(0, matrix.height() - 1, matrix.width(), c_blue);

    matrix.setCursor(scroll_x, 8);
    matrix.setTextColor(c_yellow);
    matrix.print(text);

    scroll_x -= 2;
    if (scroll_x < -total_w) {
        scroll_x = matrix.width();
    }
}

void handleSerial() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\r' || c == '\n') continue;

        if (c >= '1' && c <= '4') {
            current_demo = c - '0';
            auto_mode = false;
            Serial.printf("Вибрано Демо: %d\n", current_demo);
        } else if (c == 'a' || c == 'A') {
            auto_mode = !auto_mode;
            demo_timer = millis();
            Serial.printf("Авто-перемикання: %s\n", auto_mode ? "УВІМКНЕНО" : "ВИМКНЕНО");
        }
    }
}

void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println(F("\n========================================================"));
    Serial.println(F("    VKMatrix Fonts Benchmark (Small, Medium, Large)"));
    Serial.println(F("    Ukrainian + Latin + Weather Symbols (°C, %, Drop)"));
    Serial.println(F("========================================================"));

    matrix.setClockFrequency(1600000);
    matrix.setLatchBlanking(2);
    matrix.setClkPhase(false);
    matrix.setLowerHalfOffset(0); // За замовчуванням 0 (статичний текст)
    matrix.setPlanes(3);

    initColors();
    matrix.begin();
    Serial.println(F("[OK] VKMatrix запущено на Core 0"));

    demo_timer = millis();
}

void loop() {
    handleSerial();

    if (auto_mode) {
        if (millis() - demo_timer > 6000) {
            demo_timer = millis();
            current_demo = (current_demo % TOTAL_DEMOS) + 1;
            Serial.printf("[AUTO] Перехід на Демо %d\n", current_demo);
        }
    }

    matrix.fillScreen(0);

    switch (current_demo) {
    case 1: demo1_SmallFont(); break;
    case 2: demo2_MediumFont(); break;
    case 3: demo3_LargeFont(); break;
    case 4: demo4_RunningText(); break;
    }

    matrix.swapBuffers(false);
    delay(25);
}
