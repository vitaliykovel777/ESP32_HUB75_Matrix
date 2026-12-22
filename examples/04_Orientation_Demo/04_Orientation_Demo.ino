#include <Arduino.h>
#include "ESP32_HUB75_Matrix.h"

// ==============================================================================
// VKMatrix: Демонстрація орієнтації (Horizontal Matrix vs Vertical Matrix)
// Підтримка будь-якої кількості матриць (N = 1, 2, 3, 4...)
// ==============================================================================
// 1. Горизонтальний режим (HUB75_HORIZONTAL):
//    - Розміри: (N * 64) x 32 пікселів
//    - При N=1: 64x32
//    - При N=2: 128x32
//    - При N=3: 192x32
//    - При N=4: 256x32
//
// 2. Вертикальний режим (HUB75_VERTICAL):
//    - Кожна панель повертається на 90° у портретну орієнтацію (32x64)
//    - Загальні розміри: (N * 32) x 64 пікселів
//    - При N=1: 32x64
//    - При N=2: 64x64 (ідеальний квадратний дисплей!)
//    - При N=3: 96x64 (висота 64 пікселі вміщує повноцінний 4-рядковий дашборд!)
//    - При N=4: 128x64
//
// Якщо панелі змонтовані іншим боком (поворот на 270°), використовуйте:
//    matrix.setOrientation(HUB75_VERTICAL_FLIP);
//
// Якщо послідовність шлейфів іде справа наліво:
//    matrix.setPanelReverse(true);
// ==============================================================================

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

// Розміри каскаду: 3 панелі 64x32
#define PANEL_WIDTH   64
#define PANEL_HEIGHT  32
#define CHAIN_LENGTH  3

// Створення драйвера матриці
ESP32_HUB75_Matrix matrix(PIN_A, PIN_B, PIN_C, PIN_D,
                PIN_CLK, PIN_LAT, PIN_OE,
                true,
                PANEL_WIDTH, PANEL_HEIGHT,
                CHAIN_LENGTH,
                rgbpins);

// ------------------------------------------------------------------------------
// Демонстрація 1: Горизонтальний режим (широкий панорамний екран)
// ------------------------------------------------------------------------------
void showHorizontalDemo() {
    matrix.setOrientation(HUB75_HORIZONTAL);
    matrix.fillScreen(0);

    // Рамка по контуру
    matrix.drawRect(0, 0, matrix.width(), matrix.height(), matrix.Color888(0, 100, 255));

    // Рядок 1: Заголовок дрібним шрифтом (Small 6x8)
    matrix.setFont(HUB75_FONT_SMALL);
    matrix.setTextColor(matrix.Color888(255, 220, 0));
    matrix.setCursor(4, 3);
    matrix.print("ГОРИЗОНТАЛЬ ");
    matrix.print(matrix.width());
    matrix.print("x");
    matrix.print(matrix.height());
    matrix.print(" (N=");
    matrix.print(CHAIN_LENGTH);
    matrix.print(")");

    // Рядок 2: Середній шрифт (Medium 8x16)
    matrix.setFont(HUB75_FONT_MEDIUM);
    matrix.setTextColor(matrix.Color888(0, 255, 150));
    matrix.setCursor(4, 13);
    matrix.print("VKMatrix: Панорама");

    matrix.swapBuffers();
    delay(3500);
}

// ------------------------------------------------------------------------------
// Демонстрація 2: Вертикальний режим (багаторядковий дашборд 64 пікселі у висоту)
// ------------------------------------------------------------------------------
void showVerticalDemo() {
    matrix.setOrientation(HUB75_VERTICAL);
    matrix.fillScreen(0);

    // Рамка навколо вертикального екрана (96x64 при N=3)
    matrix.drawRect(0, 0, matrix.width(), matrix.height(), matrix.Color888(0, 200, 255));

    // Рядок 1: Заголовок (Small 6x8)
    matrix.setFont(HUB75_FONT_SMALL);
    matrix.setTextColor(matrix.Color888(255, 180, 0));
    matrix.setCursor(4, 3);
    matrix.print("ВЕРТИКАЛЬ ");
    matrix.print(matrix.width());
    matrix.print("x");
    matrix.print(matrix.height());

    // Рядок 2: Температура (Medium 8x16)
    matrix.setFont(HUB75_FONT_MEDIUM);
    matrix.setTextColor(matrix.Color888(255, 60, 60));
    matrix.setCursor(4, 15);
    matrix.print(HUB75_ICON_TEMP);
    matrix.print(" 23.8°C");

    // Рядок 3: Вологість (Medium 8x16)
    matrix.setTextColor(matrix.Color888(0, 190, 255));
    matrix.setCursor(4, 31);
    matrix.print(HUB75_ICON_HUMIDITY);
    matrix.print(" 55.4%");

    // Рядок 4: Бортова мережа / статус (Medium 8x16)
    matrix.setTextColor(matrix.Color888(50, 255, 70));
    matrix.setCursor(4, 47);
    matrix.print(HUB75_ICON_BATTERY);
    matrix.print(" 12.8V OK");

    matrix.swapBuffers();
    delay(4000);
}

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println(F("\n=== VKMatrix Orientation Demo ==="));
    Serial.printf("Chain length: %d panels\n", CHAIN_LENGTH);

    // Налаштування драйвера HUB75 під MBI5124 (як у всіх інших скетчах)
    matrix.setClockFrequency(1600000);  // 1.6 МГц швидкий зсув
    matrix.setLatchBlanking(2);         // 2 мкс блокування гасіння
    matrix.setClkPhase(false);
    matrix.setLowerHalfOffset(0);       // 0 для рівних прямокутних рамок та статичних дашбордів
    matrix.setPlanes(3);                // 3 бітплейни -> надвисока частота оновлення ~95-100 Гц!

    matrix.begin();
    Serial.println(F("Display started successfully!"));
}

void loop() {
    // 1. Показ горизонтального панорамного режиму
    showHorizontalDemo();

    // 2. Показ вертикального режиму (дашборд 64 пікселі у висоту)
    showVerticalDemo();
}
