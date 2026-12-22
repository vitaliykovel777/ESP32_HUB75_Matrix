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

// Параметри каскаду: 3 панелі 64x32 послідовно -> 192x32
#define PANEL_WIDTH   64
#define PANEL_HEIGHT  32
#define CHAIN_LENGTH  3

// Час показу заливок під час тесту (3.5 секунди)
#define COLOR_TEST_DELAY 3500

// Безпечна яскравість (0..255).
// Значення 80 дає дуже яскраве зображення зі споживанням ~1.5А без просідання 5В БЖ.
#define TEST_BRIGHTNESS 80

// Ініціалізація класу VKMatrix з подвійною буферизацією (dbuf = true)
ESP32_HUB75_Matrix matrix(PIN_A, PIN_B, PIN_C, PIN_D,
                PIN_CLK, PIN_LAT, PIN_OE,
                true, // dbuf = true (подвійний буфер)
                PANEL_WIDTH, PANEL_HEIGHT,
                CHAIN_LENGTH,
                rgbpins);

void testColorBars() {
    int section_width = matrix.width() / 4; // 192 / 4 = 48 пікселів на смугу
    matrix.fillRect(0 * section_width, 0, section_width, matrix.height(), matrix.Color888(TEST_BRIGHTNESS, 0, 0));
    matrix.fillRect(1 * section_width, 0, section_width, matrix.height(), matrix.Color888(0, TEST_BRIGHTNESS, 0));
    matrix.fillRect(2 * section_width, 0, section_width, matrix.height(), matrix.Color888(0, 0, TEST_BRIGHTNESS));
    matrix.fillRect(3 * section_width, 0, section_width, matrix.height(), matrix.Color888(TEST_BRIGHTNESS, TEST_BRIGHTNESS, TEST_BRIGHTNESS));
    matrix.swapBuffers(false);
}

void testPanelBorders() {
    matrix.fillScreen(0);
    // Панель 1 (0..63)
    matrix.drawRect(0, 0, 64, 32, matrix.Color888(0, TEST_BRIGHTNESS, 0));
    // Панель 2 (64..127)
    matrix.drawRect(64, 0, 64, 32, matrix.Color888(TEST_BRIGHTNESS, TEST_BRIGHTNESS, 0));
    // Панель 3 (128..191)
    matrix.drawRect(128, 0, 64, 32, matrix.Color888(0, TEST_BRIGHTNESS, TEST_BRIGHTNESS));
    matrix.swapBuffers(false);
}

// Тест юстування: вертикальні лінії через обидві половини матриці
void testAlignmentGrid() {
    matrix.fillScreen(0);
    for (int x = 0; x < matrix.width(); x += 8) {
        uint16_t col = (x % 64 == 0) ? matrix.Color888(TEST_BRIGHTNESS, 0, 0) : matrix.Color888(0, TEST_BRIGHTNESS, TEST_BRIGHTNESS);
        matrix.drawFastVLine(x, 0, matrix.height(), col);
    }
    matrix.drawFastHLine(0, 15, matrix.width(), matrix.Color888(40, 40, 40));
    matrix.drawFastHLine(0, 16, matrix.width(), matrix.Color888(40, 40, 40));
    matrix.swapBuffers(false);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=============================================="));
    Serial.println(F("  VKMatrix HUB75 192x32 (3x 64x32 MBI5124)"));
    Serial.println(F("  High Refresh Rate Engine (~90-100 Hz Locked)"));
    Serial.println(F("=============================================="));

    // 1. Частота тактування зсуву: 1.6 МГц (швидко і стабільно для 192 пікселів)
    matrix.setClockFrequency(1600000);

    // 2. Блокування гасіння: 2 мкс прибирає гостінг MBI5124
    matrix.setLatchBlanking(2);

    // 3. Фаза тактування CLK: false
    matrix.setClkPhase(false);

    // 4. Зсув нижньої половини: 0 за замовчуванням для статичних тестів (юстування, сітка)
    matrix.setLowerHalfOffset(0);

    // 5. Кількість площин кольору:
    // matrix.setPlanes(3); -> 3 бітплейни (512 кольорів) дають частоту оновлення ~90-100 Гц!
    // Це ПОВНІСТЮ прибирає будь-яке миготіння та ефект "хвилі зверху вниз".
    matrix.setPlanes(3);

    // Запуск матриці на Core 0
    matrix.begin();
    Serial.println(F("[OK] VKMatrix успішно запущено на Core 0"));

    // --- ТЕСТ 1: Почергова заливка кольорами (безпечна яскравість без просідання БЖ) ---
    Serial.println(F("1. ЧЕРВОНИЙ"));
    matrix.fillScreen(matrix.Color888(TEST_BRIGHTNESS, 0, 0));
    matrix.swapBuffers(false);
    delay(COLOR_TEST_DELAY);

    Serial.println(F("2. ЗЕЛЕНИЙ"));
    matrix.fillScreen(matrix.Color888(0, TEST_BRIGHTNESS, 0));
    matrix.swapBuffers(false);
    delay(COLOR_TEST_DELAY);

    Serial.println(F("3. СИНІЙ"));
    matrix.fillScreen(matrix.Color888(0, 0, TEST_BRIGHTNESS));
    matrix.swapBuffers(false);
    delay(COLOR_TEST_DELAY);

    Serial.println(F("4. БІЛИЙ"));
    matrix.fillScreen(matrix.Color888(TEST_BRIGHTNESS, TEST_BRIGHTNESS, TEST_BRIGHTNESS));
    matrix.swapBuffers(false);
    delay(COLOR_TEST_DELAY);

    // --- ТЕСТ 2: Тест смуг RGBW ---
    Serial.println(F("5. Тест смуг RGBW"));
    testColorBars();
    delay(COLOR_TEST_DELAY);

    // --- ТЕСТ 3: Межі трьох панелей ---
    Serial.println(F("6. Тест меж трьох панелей"));
    testPanelBorders();
    delay(COLOR_TEST_DELAY);

    // --- ТЕСТ 4: Тест юстування ліній ---
    Serial.println(F("7. Тест вертикального вирівнювання ліній"));
    testAlignmentGrid();
    delay(COLOR_TEST_DELAY);

    // --- ТЕСТ 5: Статичний напис на всі 3 матриці ---
    matrix.fillScreen(0);
    matrix.setTextSize(1);
    matrix.setTextWrap(false);

    matrix.setCursor(4, 4);
    matrix.setTextColor(matrix.Color888(TEST_BRIGHTNESS, 20, 20));
    matrix.print(F("PANEL 1"));

    matrix.setCursor(68, 4);
    matrix.setTextColor(matrix.Color888(20, TEST_BRIGHTNESS, 20));
    matrix.print(F("PANEL 2"));

    matrix.setCursor(132, 4);
    matrix.setTextColor(matrix.Color888(20, 40, TEST_BRIGHTNESS));
    matrix.print(F("PANEL 3"));

    matrix.setCursor(8, 18);
    matrix.setTextColor(matrix.Color888(TEST_BRIGHTNESS, TEST_BRIGHTNESS, 0));
    matrix.print(F("VK MATRIX 192x32 MBI5124 OK"));
    matrix.swapBuffers(false);
    delay(COLOR_TEST_DELAY);
}

void loop() {
    matrix.setLowerHalfOffset(1); // Зміщення 1 піксель спеціально для бігучого тексту
    static int16_t scroll_x = matrix.width();
    const char text[] = "VK Matrix HUB75 * ESP32 Core 3.x * 192x32 Cascade * MBI5124 * High Refresh 95Hz * Core 0";
    int16_t text_pixel_len = strlen(text) * 6;

    // Очищаємо задній буфер
    matrix.fillScreen(0);

    matrix.drawFastHLine(0, 0, matrix.width(), matrix.Color888(TEST_BRIGHTNESS, 0, 50));
    matrix.drawFastHLine(0, matrix.height() - 1, matrix.width(), matrix.Color888(0, 50, TEST_BRIGHTNESS));

    // Відмальовування тексту у верхній половині (y = 4)
    matrix.setTextWrap(false);
    matrix.setCursor(scroll_x, 4);
    matrix.setTextColor(matrix.Color888(0, TEST_BRIGHTNESS, TEST_BRIGHTNESS));
    matrix.print(text);

    // Додатковий рядок у нижній половині (y = 20)
    matrix.setCursor(scroll_x + 30, 20);
    matrix.setTextColor(matrix.Color888(TEST_BRIGHTNESS, TEST_BRIGHTNESS, 0));
    matrix.print(F("192x32 CASCADE OK"));

    // Синхронний своп на VSYNC
    matrix.swapBuffers(false);

    scroll_x--;
    if (scroll_x < -text_pixel_len) {
        scroll_x = matrix.width();
    }

    delay(20);
}
