# ESP32_HUB75_Matrix — High-Performance HUB75 LED Matrix Library for ESP32

Швидкісна апаратна бібліотека прямого програмного керування (optimized bit-banging) LED-матрицями з інтерфейсом **HUB75** (**1/16 scan** та **1/32 scan**, драйвери MBI5124, DP5125, ICN2038S, SM16208 тощо) для мікроконтролерів **ESP32** (Arduino Core 3.x / ESP-IDF v5).

Бібліотека оптимізована для каскадів довільної кількості панелей $N$ (наприклад, 3 панелі $64 \times 32 \to 192 \times 32$ у панорамному або $96 \times 64$ у вертикальному режимі), а також великих панелей **$128 \times 64$ (1/32 scan із 5-ю адресною лінією `E`)**. Має вбудовану повноцінну підтримку **української кирилиці UTF-8** (як у вбудованих шрифтах, так і в колекції зі **162 українізованих шрифтів Adafruit GFX у `src/FontsUA/`**), погодних та сервісних іконок, а також виводить зображення на **Core 0 через апаратний GPTimer** із високою частотою оновлення **~95–100 Гц без мерехтіння**.

> [!NOTE]
> Забезпечено зворотну сумісність на рівні типів та макросів у `ESP32_HUB75_Matrix.h`: підтримуються псевдоніми `VKMatrix`, `VK_Matrix`, `HUB75_Matrix`, `VKFastPin`, `VKMatrixOrientation` та `VK_MATRIX_*`.

---

## 🌟 Ключові особливості

1. **Фонова розгортка на Core 0 через апаратний GPTimer:**
   - Вивід на матрицю виконується у фоновому перериванні на ядрі **Core 0**.
   - Основне ядро **Core 1** повністю звільнене для користувацького коду, анімацій, Wi-Fi, WebServer або Bluetooth без падіння FPS матриці.
2. **Частота оновлення ~95–100 Гц (3 бітплейни) або 4096 кольорів (4 бітплейни):**
   - Повна відсутність мерехтіння та стробоскопічного ефекту на камері.
   - Коректне 4→3-бітне масштабування у `drawPixel()` для `nPlanes == 3` та плавна `gamma_table[256]` без провалів яскравості на низьких рівнях.
3. **Подвійна буферизація (Double Buffering) + VSYNC:**
   - Робота через два повнорозмірні графічні буфери: малювання відбувається у невидимому буфері, а показ перемикається функцією `matrix.swapBuffers()` синхронно з початком нового кадру. Нуль розривів рядків (tearing).
4. **Підтримка 1/16 scan та 1/32 scan (5 адресних ліній A–E):**
   - Панелі `64×32`, каскади `128×32`, `192×32`, `96×64`, а також панелі **`128×64` (1/32 scan)** з піном **`E`**.
5. **Динамічне перемикання орієнтації:**
   - **Horizontal Matrix (`HUB75_HORIZONTAL`)**: каскад у довжину $(N \times 64) \times 32$ (наприклад, $192 \times 32$ при 3 панелях).
   - **Vertical Matrix (`HUB75_VERTICAL` / `HUB75_VERTICAL_FLIP`)**: вертикально повернуті панелі на 90° або 270°, розміром $(N \times 32) \times 64$ (наприклад, $96 \times 64$ при 3 панелях).
   - Підтримка дзеркального порядку панелей (`setPanelReverse(true)`).
   - Перемикання виконується "на льоту" командою `setOrientation()`.
6. **Вбудована українська типографіка UTF-8 + 162 шрифти `FontsUA`:**
   - 3 вбудовані пропорційні шрифти: **Small (6×8)**, **Medium (8×16)**, **Large (12×24)** із підтримкою `І, Ї, Є, Ґ, А-Я, а-я`, латиниці, цифр та сервісних іконок.
   - **162 українізовані шрифти `Adafruit_GFX`** у папці `src/FontsUA/` (18 гарнітур у розмірах 6–18 pt) з нативним UTF-8 декодуванням у `print()`, `getTextWidth()` та `drawCenteredText()`.
7. **Ідеальна сумісність із драйверами MBI5124 / DP5125:**
   - Апаратне блокування гасіння защіпки (`setLatchBlanking(2)`), що ліквідує паразитного "привида" (ghosting).
   - Динамічне зміщення нижньої половини (`setLowerHalfOffset`): `0` для статики й геометрії, `1` для швидкого бігучого рядка.
8. **Сумісність з `Adafruit_GFX`:**
   - Підтримка всіх стандартних графічних примітивів: лінії, прямокутники, закруглені кути, кола, еліпси, трикутники та власні `GFXfont`.

---

## 🔌 Схема підключення (ESP32 до HUB75)

Бібліотека оптимізована для прямого підключення пінів ESP32 (3.3В) до роз'єму HUB75 (5В логіка чіпів MBI5124 надійно сприймає рівень 3.3В без перетворювачів рівнів):

| Сигнал HUB75 | Пін ESP32 (приклад 1/16) | Призначення |
|:---:|:---:|:---|
| **A** | **GPIO 23** | Вибір адресного рядка A |
| **B** | **GPIO 19** | Вибір адресного рядка B |
| **C** | **GPIO 5** | Вибір адресного рядка C |
| **D** | **GPIO 17** | Вибір адресного рядка D (для 1/16 та 1/32 scan) |
| **E** *(опц.)* | будь-який вільний GPIO | 5-та лінія адресації (обов'язкова для панелей висотою 64px / 1/32 scan, див. приклад `05`) |
| **CLK** | **GPIO 16** | Тактовий сигнал зсувного регістра |
| **LAT** | **GPIO 4** | Защіпка даних (Latch) |
| **OE** | **GPIO 15** | Дозвіл виводу (Output Enable, активний LOW) |
| **R1** | **GPIO 25** | Верхня половина — Червоний |
| **G1** | **GPIO 26** | Верхня половина — Зелений |
| **B1** | **GPIO 27** | Верхня половина — Синій |
| **R2** | **GPIO 14** | Нижня половина — Червоний |
| **G2** | **GPIO 12** | Нижня половина — Зелений |
| **B2** | **GPIO 13** | Нижня половина — Синій |
| **GND** | **GND** | Спільна земля (обов'язково з'єднати із землею БЖ) |

> [!IMPORTANT]
> **Живлення матриць:** Кожна панель $64 \times 32$ при повній білій заливці може споживати до 2.5–3.5 А при 5 В. Для надійної роботи використовуйте якісний блок живлення 5 В (мінімум 5–10 А для каскаду з 3 панелей) та встановіть електролітичний конденсатор 1000–2200 мкФ по лінії живлення біля входу панелей.

---

## 📦 Встановлення бібліотеки

### Залежності
Перед використанням встановіть через Arduino Library Manager (або `arduino-cli`):
- **Adafruit GFX Library** (та її залежність **Adafruit BusIO**)

### Варіант 1: Через ZIP-архів із GitHub (Arduino IDE)
1. Перейдіть на сторінку репозиторію: **[github.com/vitaliykovel777/ESP32_HUB75_Matrix](https://github.com/vitaliykovel777/ESP32_HUB75_Matrix)**.
2. Натисніть **Code → Download ZIP** (або завантажте архів зі сторінки **Releases**).
3. В Arduino IDE відкрийте меню: **Скетч → Підключити бібліотеку → Додати .ZIP бібліотеку...** та виберіть завантажений архів.
4. Готові скетчі доступні у: **Файл → Приклади → ESP32_HUB75_Matrix**.

### Варіант 2: Через `git clone`
```bash
cd <шлях_до_Arduino>/libraries
git clone https://github.com/vitaliykovel777/ESP32_HUB75_Matrix.git
```

---

## 🚀 Швидкий старт (Мінімальний приклад)

```cpp
#include <Arduino.h>
#include <ESP32_HUB75_Matrix.h>

// Піни керування
#define PIN_A     23
#define PIN_B     19
#define PIN_C     5
#define PIN_D     17
#define PIN_CLK   16
#define PIN_LAT    4
#define PIN_OE    15

// Дані RGB: R1, G1, B1, R2, G2, B2
uint8_t rgbpins[6] = {25, 26, 27, 14, 12, 13};

// Створення екземпляра для 3 панелей 64x32 (192x32)
ESP32_HUB75_Matrix matrix(PIN_A, PIN_B, PIN_C, PIN_D,
                          PIN_CLK, PIN_LAT, PIN_OE,
                          true, 64, 32, 3, rgbpins);

void setup() {
    // Налаштування таймінгів MBI5124
    matrix.setClockFrequency(1600000);  // 1.6 МГц
    matrix.setLatchBlanking(2);         // 2 мкс блокування гасіння
    matrix.setClkPhase(false);
    matrix.setLowerHalfOffset(0);       // 0 для статичного тексту
    matrix.setPlanes(3);                // 3 бітплейни -> 95-100 Гц

    matrix.begin(); // Старт GPTimer на Core 0
}

void loop() {
    matrix.fillScreen(0);

    // Рамка екрана
    matrix.drawRect(0, 0, matrix.width(), matrix.height(), matrix.Color888(0, 100, 255));

    // Текст українською по центру
    matrix.setFont(HUB75_FONT_MEDIUM);
    matrix.drawCenteredText(8, "Привіт, Україно! " HUB75_SYM_HEART, matrix.Color888(255, 215, 0));

    matrix.swapBuffers();
    delay(1000);
}
```

---

## 🔤 Шрифти та українська типографіка UTF-8

### 1. Вбудовані пропорційні шрифти (`ESP32_HUB75_Fonts.h`)

| Ідентифікатор | Висота (px) | Опис | Місткість на панелі 32px |
|---|:---:|---|---|
| `HUB75_FONT_SMALL` | **8** | Дрібний інформаційний шрифт | До 4 рядків |
| `HUB75_FONT_MEDIUM` | **16** | Чіткий читабельний текст | 2 рядки |
| `HUB75_FONT_LARGE` | **24** | Великий акцентний шрифт для заголовків | 1 рядок |

### 2. Українізовані шрифти `Adafruit_GFX` (`src/FontsUA/`)

У папці `src/FontsUA/` включено **162 готові шрифти** (18 гарнітур у 9 розмірах: `6, 7, 8, 9, 10, 12, 14, 16, 18` pt) із повною підтримкою українського алфавіту (`А-Я, а-я, І, і, Ї, ї, Є, є, Ґ, ґ`):
- **Декоративні / дисплейні:** `Bahamas`, `Cooper`, `Crystal`, `CrystalNormal`
- **Із засічками:** `TimesNRCyr`, `FreeSerif`, `FreeSerifBold`, `FreeSerifItalic`, `FreeSerifBoldItalic`
- **Без засічок:** `FreeSans`, `FreeSansBold`, `FreeSansOblique`, `FreeSansBoldOblique`
- **Моноширинні:** `CourierCyr`, `FreeMono`, `FreeMonoBold`, `FreeMonoOblique`, `FreeMonoBoldOblique`

Приклад використання:
```cpp
#include <ESP32_HUB75_Matrix.h>
#include <FontsUA/TimesNRCyr10.h>
#include <FontsUA/Bahamas14.h>

matrix.setFont(&TimesNRCyr10pt8b);
matrix.drawCenteredText(24, "ВНЕСІТЬ КОШТИ", matrix.Color888(255, 255, 0));

matrix.setFont(&Bahamas14pt8b);
matrix.drawCenteredText(50, "Їжак, Єнот, Ґанок", matrix.Color888(0, 255, 255));

// Повернення до вбудованого шрифту
matrix.setFont(HUB75_FONT_MEDIUM);
```

### 3. Спеціальні символи та погодні іконки

У текстові рядки (для вбудованих шрифтів) можна вставляти константи іконок:

| Константи | Макроси-синоніми | Відображення | Приклад використання |
|---|---|:---:|---|
| `HUB75_SYM_DEGREE` | — | **°** (градус) | `"Темп: +25" HUB75_SYM_DEGREE "C"` |
| `HUB75_SYM_DROP` | `HUB75_ICON_HUMIDITY` | 💧 (крапля) | `"Вологість: 65% " HUB75_SYM_DROP` |
| `HUB75_SYM_THERMO` | `HUB75_ICON_TEMP` | 🌡 (термометр) | `HUB75_ICON_TEMP " +22.4°C"` |
| `HUB75_SYM_LIGHTNING`| `HUB75_ICON_BATTERY` | ⚡ (блискавка / АКБ) | `HUB75_ICON_BATTERY " 14.2V"` |
| `HUB75_SYM_HEART` | `HUB75_ICON_HEART` | ♥ (серце) | `"З любов'ю " HUB75_SYM_HEART` |
| `HUB75_SYM_STAR` | `HUB75_ICON_STAR` | ★ (зірка) | `HUB75_SYM_STAR " ТОП " HUB75_SYM_STAR` |
| `HUB75_SYM_SMILEY` | — | ☺ (смайлик) | `"ДЯКУЮ! " HUB75_SYM_SMILEY` |
| `HUB75_SYM_ARROW_L` | `HUB75_ICON_ARROW_L` | ◄ (стрілка вліво) | `HUB75_ICON_ARROW_L " ВИХІД"` |
| `HUB75_SYM_ARROW_R` | `HUB75_ICON_ARROW_R` | ► (стрілка вправо) | `"ДАЛІ " HUB75_ICON_ARROW_R` |
| `HUB75_SYM_ARROW_UP` | — | ▲ (стрілка вгору) | — |
| `HUB75_SYM_ARROW_DOWN`| — | ▼ (стрілка вниз) | — |

---

## 🔄 Режими орієнтації (Horizontal vs Vertical)

Бібліотека підтримує зміну геометрії матриці "на льоту":

```cpp
// 1. Горизонтальний панорамний режим (N * 64) x 32:
matrix.setOrientation(HUB75_HORIZONTAL);
// width() поверне 192, height() поверне 32 (при N=3)

// 2. Вертикальний режим (поворот кожної панелі на 90°) (N * 32) x 64:
matrix.setOrientation(HUB75_VERTICAL);
// width() поверне 96, height() поверне 64 (при N=3)

// 3. Вертикальний режим із поворотом на 270°:
matrix.setOrientation(HUB75_VERTICAL_FLIP);

// 4. Реверс порядку панелей (якщо шлейф підключено справа наліво):
matrix.setPanelReverse(true);
```

При зміні орієнтації всі стандартні функції малювання (`drawPixel`, `drawRect`, `print` тощо) автоматично транслюють координати відповідно до обраного режиму.

---

## ⚙️ Налаштування драйвера та зміщення (`setLowerHalfOffset`)

Для усунення особливостей каскадування зсувних регістрів панелей передбачено гнучкі методи налаштування:

```cpp
// 1. Частота тактування зсуву (рекомендовано 1.6 - 2.0 МГц)
matrix.setClockFrequency(1600000);

// 2. Час гасіння OE під час защіпки LAT (2 мкс прибирає гостінг MBI5124)
matrix.setLatchBlanking(2);

// 3. Зміщення нижньої половини матриці (Y >= nRows):
// - Для статичного тексту, рамок, ліній, кіл: 0 (ідеально рівні вертикальні лінії)
matrix.setLowerHalfOffset(0);

// - Для швидкого горизонтального бігучого рядка: 1 (компенсація затримки зсуву регістрів)
matrix.setLowerHalfOffset(1);
```

---

## 📚 Повний довідник методів API

### 1. Ініціалізація та керування
- `ESP32_HUB75_Matrix(a, b, c, d, clk, lat, oe, dbuf, panel_w, panel_h, chain_len, pinlist)` — конструктор для 1/16 scan (висота 32px).
- `ESP32_HUB75_Matrix(a, b, c, d, e, clk, lat, oe, dbuf, panel_w, panel_h, chain_len, pinlist)` — конструктор із 5-ю лінією `E` для 1/32 scan (наприклад, `128×64`).
- `void begin()` — запускає фоновий таймер GPTimer на Core 0.
- `void stop()` — зупиняє розгортку та звільняє таймер.
- `bool isTimerRunning()` — перевірка активності таймера розгортки.

### 2. Подвійна буферизація та екран
- `void swapBuffers(bool copy = false)` — синхронно (VSYNC) перемикає видимий і фоновий буфери. При `copy = true` копіює новий активний кадр назад у буфер малювання.
- `void fillScreen(uint16_t color)` — заливка екрана вибраним кольором (`0` — швидке очищення через `memset`).
- `int16_t width()` / `int16_t height()` — поточні розміри екрана в пікселях з урахуванням орієнтації та повороту.

### 3. Текст і типографіка
- `void setFont(HUB75_FontSize size)` — вибір вбудованого шрифту (`HUB75_FONT_SMALL`, `HUB75_FONT_MEDIUM`, `HUB75_FONT_LARGE`).
- `void setFont(const GFXfont *f = nullptr)` — вибір зовнішнього шрифту `Adafruit_GFX` (зокрема `FontsUA/*`).
- `HUB75_FontSize getFont()` — поточний вбудований шрифт.
- `void setCursor(int16_t x, int16_t y)` — позиція курсора для друку.
- `void setTextColor(uint16_t color)` — колір тексту.
- `void setTextWrap(bool wrap)` — автоперенесення рядків (для бігучого рядка вимикати: `false`).
- `int16_t getTextWidth(const char *text)` / `getTextWidth(const String &text)` — точна ширина UTF-8 рядка в пікселях (підтримує і вбудовані шрифти, і `GFXfont`).
- `int16_t getTextHeight()` — висота поточного шрифту в пікселях.
- `void drawCenteredText(int16_t y, const char *text, int32_t color = -1)` / `drawCenteredText(int16_t y, const String &text, int32_t color = -1)` — малювання тексту по горизонтальному центру екрана.
- `print(...)` / `println(...)` — стандартне виведення тексту UTF-8.

### 4. Робота з кольором
- `uint16_t Color888(uint8_t r, uint8_t g, uint8_t b)` — конвертація RGB888 у 16-бітний формат матриці.
- `uint16_t Color888(uint8_t r, uint8_t g, uint8_t b, bool gflag)` — конвертація RGB888 із опціональною гамма-корекцією (`gflag = true`).
- `uint16_t ColorHSV(long hue, uint8_t sat, uint8_t val, bool gflag)` — формування райдужних переходів у просторі HSV (`hue` від `0` до `1535`).
- `uint16_t Color333(r, g, b)` / `Color444(r, g, b)` — швидкі кольори 3- та 4-бітної розрядності.

### 5. Тонкі налаштування розгортки та геометрії
- `void setPlanes(uint8_t planes)` — кількість бітплейнів (`3` для ~95–100 Гц або `4` для 4096 кольорів).
- `void setTargetFPS(uint8_t fps)` — цільова частота кадрів (`30..45` для 4 бітплейнів).
- `void setClockFrequency(uint32_t freq_hz)` — тактова частота зсуву (рекомендовано `1600000` Гц).
- `void setLatchBlanking(uint16_t blanking_us)` — тривалість гасіння стробу в мкс (`2` мкс).
- `void setClkPhase(bool inverted)` / `void setShiftReverse(bool reverse)` — інверсія фази тактування та напрямку зсуву.
- `void setLowerHalfOffset(int8_t offset)` — мікрозміщення нижньої половини екрана (`-1`, `0`, `1`).
- `void setOrientation(HUB75_Orientation orient)` — зміна геометрії (`HUB75_HORIZONTAL`, `HUB75_VERTICAL`, `HUB75_VERTICAL_FLIP`).
- `void setPanelReverse(bool reverse)` — інверсія порядку панелей у каскаді.
- `void setChainLength(uint8_t chain_length)` — кількість послідовно підключених панелей.

---

## 📂 Приклади з комплекту постачання

Усі приклади можна відкрити через **Файл → Приклади → ESP32_HUB75_Matrix**:

1. **`01_Basic_192x32_Demo`** — покрокове тестування матриці: заливка основними кольорами RGBW, перевірка меж трьох панелей, юстування вертикальної калібрувальної сітки та базовий бігучий рядок.
2. **`02_Geometry_Benchmark`** — тест малювання графічних примітивів: кола, прямокутники, діагональні промені Бресенхема, пульсуючі хвилі, обертові 3D каркасні куби та пружні кулі.
3. **`03_Fonts_Ukr_Latin_Demo`** — демонстрація всіх трьох вбудованих розмірів шрифту (Small, Medium, Large), друк українських літер (`І, Ї, Є, Ґ`), погодних символів (`°C`, крапля, вологість) та бігучого рядка.
4. **`04_Orientation_Demo`** — динамічна зміна геометрії екрана між панорамним горизонтальним режимом $192 \times 32$ та вертикальним дашбордом $96 \times 64$.
5. **`05_Adafruit_UkrFonts_Demo`** — робота з панеллю $128 \times 64$ (пін `E`), підключення українізованих `Adafruit_GFX` шрифтів із `FontsUA/` (`TimesNRCyr10`, `Bahamas14`) та вирівнювання через `drawCenteredText()`.

---

## 📄 Авторство та архітектура

- **Автор:** Віталій К. ([vitaliykovel777](https://github.com/vitaliykovel777))
- **Архітектура:** Bit-banging HUB75 ESP32 GPTimer Core 0 Driver.
- **Базова графіка:** Сумісність з API `Adafruit_GFX`.
