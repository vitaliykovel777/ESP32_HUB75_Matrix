#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <cmath>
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

// Безпечна яскравість (0..255) для стабільності БЖ
#define BRIGHT 90

// Ініціалізація класу VKMatrix з подвійною буферизацією (dbuf = true)
ESP32_HUB75_Matrix matrix(PIN_A, PIN_B, PIN_C, PIN_D,
                PIN_CLK, PIN_LAT, PIN_OE,
                true,
                PANEL_WIDTH, PANEL_HEIGHT,
                CHAIN_LENGTH,
                rgbpins);

// ==============================================================
// 2. Колірна палітра
// ==============================================================
uint16_t c_red, c_green, c_blue, c_white, c_yellow, c_cyan, c_magenta, c_orange, c_gray;

void initColors() {
    c_red     = matrix.Color888(BRIGHT, 0, 0);
    c_green   = matrix.Color888(0, BRIGHT, 0);
    c_blue    = matrix.Color888(0, 0, BRIGHT);
    c_white   = matrix.Color888(BRIGHT, BRIGHT, BRIGHT);
    c_yellow  = matrix.Color888(BRIGHT, BRIGHT, 0);
    c_cyan    = matrix.Color888(0, BRIGHT, BRIGHT);
    c_magenta = matrix.Color888(BRIGHT, 0, BRIGHT);
    c_orange  = matrix.Color888(BRIGHT, BRIGHT / 2, 0);
    c_gray    = matrix.Color888(35, 35, 35);
}

// ==============================================================
// 3. Змінні стану та керування сценами
// ==============================================================
uint8_t current_scene = 1;
const uint8_t TOTAL_SCENES = 7;
uint32_t scene_timer = 0;
bool auto_advance = true;
const uint32_t SCENE_DURATION_MS = 6000; // 6 секунд на сцену

// Прототипи функцій сцен
void scene1_BasicPrimitives();
void scene2_ConcentricShapes();
void scene3_RayFanAndSeams();
void scene4_PulsingWaves();
void scene5_Rotating3DCubes();
void scene6_BouncingBalls();
void scene7_CalibrationGrid();
void printSceneInfo();

// ==============================================================
// СЦЕНА 1: Базові примітиви (Контури та Заливки)
// ==============================================================
void scene1_BasicPrimitives() {
    // Панель 1 (0..63): Прямокутники та скруглені прямокутники
    matrix.drawRect(2, 2, 28, 13, c_red);
    matrix.fillRect(4, 4, 24, 9, matrix.Color888(30, 0, 0));

    matrix.drawRoundRect(33, 2, 28, 13, 3, c_yellow);
    matrix.fillRoundRect(35, 4, 24, 9, 2, matrix.Color888(30, 30, 0));

    matrix.drawRect(2, 17, 28, 13, c_green);
    matrix.drawRoundRect(33, 17, 28, 13, 3, c_cyan);

    // Панель 2 (64..127): Кола та Еліпси (VKMatrix native)
    matrix.drawCircle(64 + 16, 8, 7, c_magenta);
    matrix.fillCircle(64 + 16, 23, 7, c_blue);

    // Оптимізовані еліпси VKMatrix
    matrix.ellipse(64 + 46, 8, 14, 6, c_orange);
    matrix.fillEllipse(64 + 46, 23, 14, 6, matrix.Color888(0, 35, 35));
    matrix.ellipse(64 + 46, 23, 14, 6, c_cyan);

    // Панель 3 (128..191): Трикутники та складні багатокутники
    matrix.drawTriangle(128 + 16, 2, 128 + 4, 14, 128 + 28, 14, c_yellow);
    matrix.fillTriangle(128 + 16, 17, 128 + 4, 29, 128 + 28, 29, c_red);

    matrix.drawTriangle(128 + 46, 14, 128 + 34, 2, 128 + 58, 2, c_green);
    matrix.fillTriangle(128 + 46, 17, 128 + 34, 29, 128 + 58, 29, c_magenta);

    // Маркери меж панелей для перевірки
    matrix.drawFastVLine(63, 0, 32, c_gray);
    matrix.drawFastVLine(127, 0, 32, c_gray);
}

// ==============================================================
// СЦЕНА 2: Концентричні фігури (Concentric Geometric Patterns)
// ==============================================================
void scene2_ConcentricShapes() {
    // Панель 1 (0..63): Концентричні прямокутники
    for (int i = 0; i < 15; i += 3) {
        uint16_t col = (i % 6 == 0) ? c_cyan : c_blue;
        matrix.drawRect(31 - i * 2, 15 - i, (i * 2 + 1) * 2, (i + 1) * 2, col);
    }

    // Панель 2 (64..127): Концентричні кола (Target / Bullseye)
    for (int r = 1; r <= 15; r += 2) {
        uint16_t col = (r % 4 == 1) ? c_red : c_yellow;
        matrix.drawCircle(96, 15, r, col);
    }
    matrix.drawPixel(96, 15, c_white);

    // Панель 3 (128..191): Концентричні ромби
    for (int d = 2; d <= 15; d += 3) {
        uint16_t col = (d % 6 == 2) ? c_green : c_magenta;
        matrix.drawLine(160, 15 - d, 160 + d * 2, 15, col);
        matrix.drawLine(160 + d * 2, 15, 160, 15 + d, col);
        matrix.drawLine(160, 15 + d, 160 - d * 2, 15, col);
        matrix.drawLine(160 - d * 2, 15, 160, 15 - d, col);
    }

    matrix.drawFastVLine(63, 0, 32, c_gray);
    matrix.drawFastVLine(127, 0, 32, c_gray);
}

// ==============================================================
// СЦЕНА 3: Діагональні промені та шви (Ray Fan & Seam Alignment)
// ==============================================================
void scene3_RayFanAndSeams() {
    // Промені з лівого верхнього кута (0, 0)
    for (int x = 0; x < 192; x += 12) {
        matrix.drawLine(0, 0, x, 31, c_blue);
    }
    // Промені з правого верхнього кута (191, 0)
    for (int x = 0; x < 192; x += 12) {
        matrix.drawLine(191, 0, x, 31, c_magenta);
    }
    // Горизонтальні та вертикальні калібрувальні осі
    matrix.drawFastHLine(0, 0, 192, c_white);
    matrix.drawFastHLine(0, 15, 192, c_yellow);
    matrix.drawFastHLine(0, 16, 192, c_yellow);
    matrix.drawFastHLine(0, 31, 192, c_white);

    // Лінії стиків між панелями
    matrix.drawFastVLine(63, 0, 32, c_green);
    matrix.drawFastVLine(64, 0, 32, c_green);
    matrix.drawFastVLine(127, 0, 32, c_red);
    matrix.drawFastVLine(128, 0, 32, c_red);
}

// ==============================================================
// СЦЕНА 4: Пульсуючі хвилі (Pulsing Circles & Expanding Ripples)
// ==============================================================
void scene4_PulsingWaves() {
    static float wave_phase = 0;
    wave_phase += 0.12f;

    int centers_x[3] = {31, 95, 159};

    for (int p = 0; p < 3; p++) {
        int cx = centers_x[p];
        for (int r = 2; r < 28; r += 4) {
            float dist = r - wave_phase * 4;
            while (dist < 0) dist += 24;
            int cur_r = (int)dist % 24;
            if (cur_r > 0 && cur_r < 24) {
                uint16_t col;
                if (p == 0) col = matrix.Color888(BRIGHT - cur_r * 3, 0, cur_r * 3);
                else if (p == 1) col = matrix.Color888(0, BRIGHT - cur_r * 3, cur_r * 3);
                else col = matrix.Color888(cur_r * 3, BRIGHT - cur_r * 3, 0);

                matrix.drawCircle(cx, 15, cur_r, col);
            }
        }
    }
}

// ==============================================================
// СЦЕНА 5: Обертові 3D каркасні куби (Rotating 3D Wireframe Cubes)
// ==============================================================
struct Point3D {
    float x, y, z;
};

static const Point3D cube_vertices[8] = {
    {-8, -8, -8}, { 8, -8, -8}, { 8,  8, -8}, {-8,  8, -8},
    {-8, -8,  8}, { 8, -8,  8}, { 8,  8,  8}, {-8,  8,  8}
};

static const uint8_t cube_edges[12][2] = {
    {0, 1}, {1, 2}, {2, 3}, {3, 0},
    {4, 5}, {5, 6}, {6, 7}, {7, 4},
    {0, 4}, {1, 5}, {2, 6}, {3, 7}
};

void draw3DCube(int16_t screen_cx, int16_t screen_cy, float angle_x, float angle_y, float angle_z, uint16_t color) {
    int16_t proj_x[8];
    int16_t proj_y[8];

    float cos_x = cos(angle_x), sin_x = sin(angle_x);
    float cos_y = cos(angle_y), sin_y = sin(angle_y);
    float cos_z = cos(angle_z), sin_z = sin(angle_z);

    for (int i = 0; i < 8; i++) {
        float x = cube_vertices[i].x;
        float y = cube_vertices[i].y;
        float z = cube_vertices[i].z;

        // Обертання навколо X
        float y1 = y * cos_x - z * sin_x;
        float z1 = y * sin_x + z * cos_x;

        // Обертання навколо Y
        float x2 = x * cos_y + z1 * sin_y;

        // Обертання навколо Z
        float x3 = x2 * cos_z - y1 * sin_z;
        float y3 = x2 * sin_z + y1 * cos_z;

        // Ортогональна проекція на площину дисплея
        proj_x[i] = screen_cx + (int16_t)x3;
        proj_y[i] = screen_cy + (int16_t)y3;
    }

    // Відмальовування 12 ребер куба
    for (int i = 0; i < 12; i++) {
        uint8_t i0 = cube_edges[i][0];
        uint8_t i1 = cube_edges[i][1];
        matrix.drawLine(proj_x[i0], proj_y[i0], proj_x[i1], proj_y[i1], color);
    }
}

void scene5_Rotating3DCubes() {
    static float angle = 0;
    angle += 0.05f;

    // Куб 1 на Панелі 1 (X: 31, обертання X + Y)
    draw3DCube(31, 15, angle, angle * 0.7f, 0, c_cyan);

    // Куб 2 на Панелі 2 (X: 95, повне 3D обертання X, Y, Z)
    draw3DCube(95, 15, angle * 0.8f, angle, angle * 1.2f, c_yellow);

    // Куб 3 на Панелі 3 (X: 159, обертання Y + Z)
    draw3DCube(159, 15, 0, angle * 0.9f, angle * 1.1f, c_magenta);

    matrix.drawFastVLine(63, 0, 32, c_gray);
    matrix.drawFastVLine(127, 0, 32, c_gray);
}

// ==============================================================
// СЦЕНА 6: Пружні геометричні кулі (Bouncing Balls)
// ==============================================================
struct Ball {
    float x, y;
    float vx, vy;
    int8_t radius;
    uint16_t color;
    bool filled;
};

static Ball balls[5] = {
    {20, 10,  1.3f,  0.9f, 4, 0, true},
    {80, 20, -1.1f,  1.2f, 5, 0, false},
    {140, 8,  1.4f, -0.8f, 3, 0, true},
    {50, 25, -0.9f, -1.3f, 6, 0, false},
    {110, 15, 1.2f,  1.1f, 4, 0, true}
};

void scene6_BouncingBalls() {
    balls[0].color = c_red;
    balls[1].color = c_green;
    balls[2].color = c_yellow;
    balls[3].color = c_cyan;
    balls[4].color = c_magenta;

    // Рамка поля
    matrix.drawRect(0, 0, 192, 32, c_white);

    for (int i = 0; i < 5; i++) {
        // Оновлення фізики
        balls[i].x += balls[i].vx;
        balls[i].y += balls[i].vy;

        // Відбиття від стінок X
        if (balls[i].x - balls[i].radius <= 1) {
            balls[i].x = balls[i].radius + 1;
            balls[i].vx = -balls[i].vx;
        } else if (balls[i].x + balls[i].radius >= 190) {
            balls[i].x = 190 - balls[i].radius;
            balls[i].vx = -balls[i].vx;
        }

        // Відбиття від стінок Y
        if (balls[i].y - balls[i].radius <= 1) {
            balls[i].y = balls[i].radius + 1;
            balls[i].vy = -balls[i].vy;
        } else if (balls[i].y + balls[i].radius >= 30) {
            balls[i].y = 30 - balls[i].radius;
            balls[i].vy = -balls[i].vy;
        }

        // Відмальовування
        if (balls[i].filled) {
            matrix.fillCircle((int16_t)balls[i].x, (int16_t)balls[i].y, balls[i].radius, balls[i].color);
        } else {
            matrix.drawCircle((int16_t)balls[i].x, (int16_t)balls[i].y, balls[i].radius, balls[i].color);
            matrix.drawPixel((int16_t)balls[i].x, (int16_t)balls[i].y, c_white);
        }
    }
}

// ==============================================================
// СЦЕНА 7: Сітка калібрування пікселів (Calibration Grid)
// ==============================================================
void scene7_CalibrationGrid() {
    // Шахова дошка 4x4 пікселі на Панелі 1 (0..63)
    for (int y = 0; y < 32; y += 4) {
        for (int x = 0; x < 64; x += 4) {
            if (((x / 4) + (y / 4)) % 2 == 0) {
                matrix.fillRect(x, y, 4, 4, matrix.Color888(30, 30, 30));
            }
        }
    }

    // Сітка ліній з кроком 8 пікселів на Панелі 2 (64..127)
    for (int x = 64; x < 128; x += 8) {
        matrix.drawFastVLine(x, 0, 32, matrix.Color888(0, 35, 35));
    }
    for (int y = 0; y < 32; y += 8) {
        matrix.drawFastHLine(64, y, 64, matrix.Color888(0, 35, 35));
    }
    // Центральне перехрестя Панелі 2
    matrix.drawFastHLine(64, 15, 64, c_yellow);
    matrix.drawFastHLine(64, 16, 64, c_yellow);
    matrix.drawFastVLine(95, 0, 32, c_yellow);
    matrix.drawFastVLine(96, 0, 32, c_yellow);

    // Тест окремих пікселів (Single Pixel Dot Grid) на Панелі 3 (128..191)
    for (int y = 2; y < 30; y += 3) {
        for (int x = 130; x < 190; x += 3) {
            matrix.drawPixel(x, y, c_cyan);
        }
    }

    // Рамка навколо всього екрана 192x32
    matrix.drawRect(0, 0, 192, 32, c_white);

    // Мітки стиків панелей (червоні та зелені маркери)
    matrix.drawFastVLine(63, 0, 32, c_green);
    matrix.drawFastVLine(64, 0, 32, c_green);
    matrix.drawFastVLine(127, 0, 32, c_red);
    matrix.drawFastVLine(128, 0, 32, c_red);
}

// ==============================================================
// 4. Обробка команд Serial Monitor
// ==============================================================
void handleSerialCommands() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\r' || c == '\n') continue;

        if (c >= '1' && c <= '7') {
            current_scene = c - '0';
            auto_advance = false;
            printSceneInfo();
        } else if (c == 'n' || c == 'N') {
            current_scene = (current_scene % TOTAL_SCENES) + 1;
            printSceneInfo();
        } else if (c == 'p' || c == 'P') {
            current_scene = (current_scene == 1) ? TOTAL_SCENES : current_scene - 1;
            printSceneInfo();
        } else if (c == 'a' || c == 'A') {
            auto_advance = !auto_advance;
            scene_timer = millis();
            Serial.printf("Авто-перемикання сцен: %s\n", auto_advance ? "УВІМКНЕНО" : "ВИМКНЕНО (РУЧНИЙ)");
        } else if (c == '?') {
            Serial.println(F("\n=== КЕРУВАННЯ ТЕСТОМ ГЕОМЕТРІЇ ==="));
            Serial.println(F("  '1' - '7' : Вибрати сцену"));
            Serial.println(F("  'N' / 'P' : Наступна / Попередня сцена"));
            Serial.println(F("  'A'       : Авто-цикл (ON/OFF)"));
            Serial.println(F("==================================\n"));
        }
    }
}

void printSceneInfo() {
    Serial.printf("\n[СЦЕНА %d / %d] ", current_scene, TOTAL_SCENES);
    switch (current_scene) {
    case 1: Serial.println(F("Базові примітиви (Rect, RoundRect, Circle, Ellipse, Triangle)")); break;
    case 2: Serial.println(F("Концентричні фігури (Прямокутники, Кола Bullseye, Ромби)")); break;
    case 3: Serial.println(F("Діагональні промені Бресенхема та шви стиків")); break;
    case 4: Serial.println(F("Анімовані пульсуючі хвилі (Pulsing Circles)")); break;
    case 5: Serial.println(F("3D Обертові каркасні куби (Wireframe 3D Cubes)")); break;
    case 6: Serial.println(F("Пружні кулі у русі (Bouncing Balls)")); break;
    case 7: Serial.println(F("Сітка калібрування пікселів (Checkerboard, Grid, Single Dots)")); break;
    }
}

// ==============================================================
// 5. Головні функції SETUP та LOOP
// ==============================================================
void setup() {
    Serial.begin(115200);
    delay(500);

    Serial.println(F("\n========================================================"));
    Serial.println(F("    VKMatrix Geometry & 3D Benchmark (192x32 HUB75)"));
    Serial.println(F("========================================================"));

    // Налаштування драйвера HUB75 під MBI5124
    matrix.setClockFrequency(1600000);  // 1.6 МГц тактування
    matrix.setLatchBlanking(2);         // 2 мкс блокування гасіння
    matrix.setClkPhase(false);
    matrix.setLowerHalfOffset(0);       // 0 для ідеально рівних геометричних фігур, 3D кубів та калібрувальної сітки
    matrix.setPlanes(3);                // 3 бітплейни -> ~95-100 Гц

    initColors();

    // Запуск матриці на Core 0
    matrix.begin();
    Serial.println(F("[OK] VKMatrix запущено на Core 0 (частота оновлення ~95-100 Гц)"));

    printSceneInfo();
    scene_timer = millis();
}

void loop() {
    handleSerialCommands();

    // Автоматичне перемикання сцен кожні 6 секунд (якщо увімкнено)
    if (auto_advance) {
        if (millis() - scene_timer > SCENE_DURATION_MS) {
            scene_timer = millis();
            current_scene = (current_scene % TOTAL_SCENES) + 1;
            printSceneInfo();
        }
    }

    // Очищення заднього буфера
    matrix.fillScreen(0);

    // Відмальовування вибраної сцени
    switch (current_scene) {
    case 1: scene1_BasicPrimitives(); break;
    case 2: scene2_ConcentricShapes(); break;
    case 3: scene3_RayFanAndSeams(); break;
    case 4: scene4_PulsingWaves(); break;
    case 5: scene5_Rotating3DCubes(); break;
    case 6: scene6_BouncingBalls(); break;
    case 7: scene7_CalibrationGrid(); break;
    }

    // Синхронний своп на VSYNC
    matrix.swapBuffers(false);

    // Плавна анімація ~40 FPS (25 мс)
    delay(25);
}
