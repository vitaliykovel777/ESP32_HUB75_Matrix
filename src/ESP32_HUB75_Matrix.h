#ifndef ESP32_HUB75_MATRIX_H
#define ESP32_HUB75_MATRIX_H

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include "ESP32_HUB75_Fonts.h"
#include "driver/gptimer.h"
#include "esp_ipc.h"
#include "esp_rom_sys.h"
#include "soc/gpio_struct.h"
#include "hal/gpio_ll.h"

// Прецизійна затримка на рівні тактів процесора Xtensa
static inline void IRAM_ATTR vk_delay_cycles(uint32_t cycles) {
#if defined(__XTENSA__)
    uint32_t start;
    asm volatile("rsr.ccount %0" : "=a"(start));
    while (1) {
        uint32_t current;
        asm volatile("rsr.ccount %0" : "=a"(current));
        if ((current - start) >= cycles) break;
    }
#else
    for (volatile uint32_t i = 0; i < cycles; i++) {
        asm volatile("nop");
    }
#endif
}

// Швидкий доступ до регістрів GPIO ESP32 (Bank 0: 0-31, Bank 1: 32-39)
struct HUB75_FastPin {
    volatile uint32_t *set_reg;
    volatile uint32_t *clr_reg;
    uint32_t mask;
    int8_t pin;

    HUB75_FastPin() : set_reg(nullptr), clr_reg(nullptr), mask(0), pin(-1) {}

    void init(int8_t p) {
        pin = p;
        if (p < 0) {
            set_reg = nullptr;
            clr_reg = nullptr;
            mask = 0;
            return;
        }
        pinMode(p, OUTPUT);
        if (p < 32) {
            set_reg = (volatile uint32_t *)&GPIO.out_w1ts;
            clr_reg = (volatile uint32_t *)&GPIO.out_w1tc;
            mask = 1UL << p;
        } else {
            set_reg = (volatile uint32_t *)&GPIO.out1_w1ts.val;
            clr_reg = (volatile uint32_t *)&GPIO.out1_w1tc.val;
            mask = 1UL << (p - 32);
        }
    }

    inline void IRAM_ATTR set() const {
        if (set_reg) *set_reg = mask;
    }
    inline void IRAM_ATTR clear() const {
        if (clr_reg) *clr_reg = mask;
    }
    inline void IRAM_ATTR write(bool high) const {
        if (high) set();
        else clear();
    }
};

// Орієнтація матриць у просторі
enum HUB75_Orientation {
    HUB75_HORIZONTAL    = 0, // Горизонтальні матриці: (N * 64) x 32
    HUB75_VERTICAL      = 1, // Вертикальні матриці: (N * 32) x 64 (поворот на 90°)
    HUB75_VERTICAL_FLIP = 2  // Вертикальні матриці: (N * 32) x 64 (поворот на 270°)
};

class ESP32_HUB75_Matrix : public Adafruit_GFX {
public:
    // Конструктор каскаду (за замовчуванням dbuf = true для стабільності без розривів)
    ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c, uint8_t d,
             uint8_t clk, uint8_t lat, uint8_t oe,
             bool dbuf = true,
             uint16_t panel_width = 64, uint16_t panel_height = 32,
             uint8_t chain_length = 3,
             const uint8_t *pinlist = nullptr);

    ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e,
             uint8_t clk, uint8_t lat, uint8_t oe,
             bool dbuf = true,
             uint16_t panel_width = 64, uint16_t panel_height = 32,
             uint8_t chain_length = 3,
             const uint8_t *pinlist = nullptr);

    ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c, uint8_t d,
             uint8_t clk, uint8_t lat, uint8_t oe,
             bool dbuf, uint16_t width,
             const uint8_t *pinlist = nullptr);

    ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c,
             uint8_t clk, uint8_t lat, uint8_t oe,
             bool dbuf, uint16_t width = 32,
             const uint8_t *pinlist = nullptr);

    virtual ~ESP32_HUB75_Matrix();

    void begin();
    void stop();

    // Графічні функції
    virtual void drawPixel(int16_t x, int16_t y, uint16_t c) override;
    virtual void fillScreen(uint16_t c) override;
    void setRotation(uint8_t r);
    void swapBuffers(bool copy = false);
    void dumpMatrix();
    uint8_t *backBuffer();

    void xLine(int x0, int x1, int y, uint16_t color);
    void ellipse(int x, int y, int rx, int ry, uint16_t color);
    void fillEllipse(int x, int y, int rx, int ry, uint16_t color);

    uint16_t Color333(uint8_t r, uint8_t g, uint8_t b);
    uint16_t Color444(uint8_t r, uint8_t g, uint8_t b);
    uint16_t Color888(uint8_t r, uint8_t g, uint8_t b);
    uint16_t Color888(uint8_t r, uint8_t g, uint8_t b, bool gflag);
    uint16_t ColorHSV(long hue, uint8_t sat, uint8_t val, bool gflag);

    // Робота з трьома розмірами шрифтів (UTF-8 Латиниця + Українська + Символи)
    void setFont(HUB75_FontSize size);
    void setFont(uint8_t size);
    void setFont(const GFXfont *f = nullptr);
    HUB75_FontSize getFont() const { return _current_font; }

    virtual size_t write(uint8_t c) override;
    uint8_t getCharWidth(uint8_t code) const;
    int16_t getTextWidth(const char *text);
    int16_t getTextWidth(const String &text);
    int16_t getTextHeight() const;
    void drawCenteredText(int16_t y, const char *text, int32_t color = -1);
    void drawCenteredText(int16_t y, const String &text, int32_t color = -1);

    void drawCharCustom(int16_t x, int16_t y, uint8_t c, uint16_t color, uint16_t bg, HUB75_FontSize font_size);

    // Налаштування орієнтації (Horizontal Matrix vs Vertical Matrix для будь-якої кількості матриць N)
    void setOrientation(HUB75_Orientation orient);
    void setOrientation(uint8_t orient);
    HUB75_Orientation getOrientation() const { return _orientation; }
    void setChainLength(uint8_t chain_length);
    uint8_t getChainLength() const { return _chain_length; }
    void setPanelReverse(bool reverse);
    bool getPanelReverse() const { return _panel_reverse; }

    // Налаштування цільової частоти кадрів (30-45 FPS) та таймінгів MBI5124
    void setTargetFPS(uint8_t fps); // 30 .. 45 FPS (за замовчуванням 40 FPS)
    void setPlanes(uint8_t planes); // 3 або 4 бітплейни
    void setClkPhase(bool inverted);
    void setLatchBlanking(uint16_t blanking_us);
    void setClockDelayCycles(uint32_t cycles);
    void setClockFrequency(uint32_t freq_hz);
    void setShiftReverse(bool reverse);
    void setLowerHalfOffset(int8_t offset); // Зсув нижньої половини (+1, -1, 0)
    int8_t getLowerHalfOffset() const { return _lower_offset; }
    bool isTimerRunning() const { return _timer_running; }

    bool handleInterrupt();
    void startTimerOnCurrentCore();

private:
    void init(uint8_t rows, uint8_t a, uint8_t b, uint8_t c, int8_t d, int8_t e,
              uint8_t clk, uint8_t lat, uint8_t oe, bool dbuf,
              uint16_t total_width, const uint8_t *pinlist);

    void calculateTimings();
    void shiftOutRow(uint8_t row, uint8_t plane);
    inline void setRowAddress(uint8_t r);
    inline void pulseLatch();
    inline void turnOE(bool disable);

    HUB75_FastPin _pin_clk, _pin_lat, _pin_oe;
    HUB75_FastPin _pin_a, _pin_b, _pin_c, _pin_d, _pin_e;
    uint8_t _rgbpins[6];

    uint32_t _expand_set[256];
    uint32_t _expand_clr[256];
    uint32_t _rgbmask, _clk_mask, _rgbclkmask;

    uint32_t _addr_bank0_set[32], _addr_bank0_clr[32];
    uint32_t _addr_bank1_set[32], _addr_bank1_clr[32];
    uint32_t _addr_bank0_all, _addr_bank1_all;

    uint8_t nRows;
    uint8_t nPlanes;
    uint8_t *matrixbuff[2];
    volatile uint8_t backindex;
    volatile bool swapflag;

    volatile uint8_t _row;
    volatile uint8_t _plane;

    bool _clk_phase_inverted;
    uint16_t _latch_blanking_us;
    uint32_t _clk_delay_cycles;
    uint8_t  _target_fps;
    uint16_t _plane_durations[4];
    uint16_t _est_shift_us;
    uint32_t _cpu_mhz;
    bool _shift_reverse;
    int8_t _lower_offset;

    gptimer_handle_t _gptimer;
    gptimer_alarm_config_t _alarm_config;
    bool _timer_running;

    // Орієнтація та каскадування
    HUB75_Orientation _orientation;
    uint8_t _chain_length;
    uint16_t _phys_width;
    bool _panel_reverse;

    // Внутрішній стан шрифтів та декодування UTF-8
    HUB75_FontSize _current_font;
    uint8_t _utf8_state;
    uint8_t _utf8_prefix;
    uint8_t decode_utf8(uint8_t c);
};


// ==============================================================================
// Зворотна сумісність (Backward Compatibility)
// ==============================================================================
typedef ESP32_HUB75_Matrix VKMatrix;
typedef ESP32_HUB75_Matrix VK_Matrix;
typedef ESP32_HUB75_Matrix HUB75_Matrix;
typedef HUB75_FastPin VKFastPin;
typedef HUB75_Orientation VKMatrixOrientation;
#define VK_MATRIX_HORIZONTAL   HUB75_HORIZONTAL
#define VK_MATRIX_VERTICAL     HUB75_VERTICAL
#define VK_MATRIX_VERTICAL_FLIP HUB75_VERTICAL_FLIP

#endif // ESP32_HUB75_MATRIX_H
