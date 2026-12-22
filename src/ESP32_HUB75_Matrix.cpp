#include "ESP32_HUB75_Matrix.h"
#include <esp_heap_caps.h>
#include <cmath>

#ifndef _swap_int16_t
#define _swap_int16_t(a, b) { int16_t t = a; a = b; b = t; }
#endif

// Таблиця гамма-корекції (8-біт вхід -> 4-біт вихід)
static const uint8_t gamma_table[256] = {
    0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03,
    0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03,
    0x03, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04,
    0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05,
    0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06,
    0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x06, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
    0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08,
    0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x08, 0x09, 0x09, 0x09, 0x09, 0x09, 0x09, 0x09,
    0x09, 0x09, 0x09, 0x09, 0x09, 0x09, 0x09, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0A,
    0x0A, 0x0A, 0x0A, 0x0A, 0x0A, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B,
    0x0B, 0x0B, 0x0B, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C, 0x0C,
    0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0D, 0x0E, 0x0E, 0x0E,
    0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F, 0x0F
};

// GPTimer ISR callback
static bool IRAM_ATTR timerCallback(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx) {
    VKMatrix *matrix = (VKMatrix *)user_ctx;
    return matrix->handleInterrupt();
}

// IPC callback for Core 0 binding
#if !CONFIG_FREERTOS_UNICORE
static void IRAM_ATTR startTimerCore0_ipc(void *arg) {
    VKMatrix *matrix = (VKMatrix *)arg;
    matrix->startTimerOnCurrentCore();
}
#endif

ESP32_HUB75_Matrix::ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c, uint8_t d,
                   uint8_t clk, uint8_t lat, uint8_t oe,
                   bool dbuf,
                   uint16_t panel_width, uint16_t panel_height,
                   uint8_t chain_length,
                   const uint8_t *pinlist)
    : Adafruit_GFX(panel_width * chain_length, panel_height) {
    _chain_length = chain_length;
    init(panel_height / 2, a, b, c, d, -1, clk, lat, oe, dbuf, panel_width * chain_length, pinlist);
}

ESP32_HUB75_Matrix::ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c, uint8_t d, uint8_t e,
                   uint8_t clk, uint8_t lat, uint8_t oe,
                   bool dbuf,
                   uint16_t panel_width, uint16_t panel_height,
                   uint8_t chain_length,
                   const uint8_t *pinlist)
    : Adafruit_GFX(panel_width * chain_length, panel_height) {
    _chain_length = chain_length;
    init(panel_height / 2, a, b, c, d, e, clk, lat, oe, dbuf, panel_width * chain_length, pinlist);
}

ESP32_HUB75_Matrix::ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c, uint8_t d,
                   uint8_t clk, uint8_t lat, uint8_t oe,
                   bool dbuf, uint16_t width,
                   const uint8_t *pinlist)
    : Adafruit_GFX(width, 32) {
    _chain_length = (width >= 64) ? (width / 64) : 1;
    init(16, a, b, c, d, -1, clk, lat, oe, dbuf, width, pinlist);
}

ESP32_HUB75_Matrix::ESP32_HUB75_Matrix(uint8_t a, uint8_t b, uint8_t c,
                   uint8_t clk, uint8_t lat, uint8_t oe,
                   bool dbuf, uint16_t width,
                   const uint8_t *pinlist)
    : Adafruit_GFX(width, 16) {
    _chain_length = (width >= 32) ? (width / 32) : 1;
    init(8, a, b, c, -1, -1, clk, lat, oe, dbuf, width, pinlist);
}

ESP32_HUB75_Matrix::~ESP32_HUB75_Matrix() {
    stop();
    if (matrixbuff[0]) {
        free(matrixbuff[0]);
        matrixbuff[0] = nullptr;
        matrixbuff[1] = nullptr;
    }
}

void ESP32_HUB75_Matrix::init(uint8_t rows, uint8_t a, uint8_t b, uint8_t c, int8_t d, int8_t e,
                    uint8_t clk, uint8_t lat, uint8_t oe, bool dbuf,
                    uint16_t total_width, const uint8_t *pinlist) {
    nRows = rows;
    _phys_width = total_width;
    if (_chain_length == 0) {
        _chain_length = (total_width >= 64) ? (total_width / 64) : 1;
    }
    _orientation = HUB75_HORIZONTAL;
    _panel_reverse = false;
    _width = total_width;
    _height = rows * 2;
    nPlanes = 4;        // За замовчуванням 4 бітплейни (4096 кольорів)
    _target_fps = 40;   // За замовчуванням 40 FPS (золота середина 30-45 FPS)

    static const uint8_t defaultrgbpins[] = {27, 26, 14, 12, 25, 15};
    memcpy(_rgbpins, pinlist ? pinlist : defaultrgbpins, sizeof(_rgbpins));

    // Виділення пам'яті під 4 бітплейни для фізичної ширини
    size_t buffsize = (size_t)_phys_width * nRows * 4;
    size_t allocsize = dbuf ? (buffsize * 2) : buffsize;

    matrixbuff[0] = (uint8_t *)heap_caps_malloc(allocsize, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (!matrixbuff[0]) {
        matrixbuff[0] = (uint8_t *)malloc(allocsize);
    }
    if (matrixbuff[0]) {
        memset(matrixbuff[0], 0, allocsize);
        matrixbuff[1] = dbuf ? &matrixbuff[0][buffsize] : matrixbuff[0];
    } else {
        matrixbuff[1] = nullptr;
    }

    backindex = 0;
    swapflag = false;
    _row = 0;
    _plane = 0;

    _pin_clk.init(clk);
    _pin_lat.init(lat);
    _pin_oe.init(oe);
    _pin_a.init(a);
    _pin_b.init(b);
    _pin_c.init(c);
    _pin_d.init(d);
    _pin_e.init(e);

    _pin_oe.set();
    _pin_lat.clear();
    _pin_clk.clear();
    _pin_a.clear();
    _pin_b.clear();
    _pin_c.clear();
    _pin_d.clear();
    _pin_e.clear();

    for (uint8_t i = 0; i < 6; i++) {
        pinMode(_rgbpins[i], OUTPUT);
        digitalWrite(_rgbpins[i], LOW);
    }

    _rgbmask = 0;
    uint32_t rgb_indiv_masks[6];
    for (uint8_t i = 0; i < 6; i++) {
        rgb_indiv_masks[i] = (1UL << _rgbpins[i]);
        _rgbmask |= rgb_indiv_masks[i];
    }

    _clk_mask = (1UL << clk);
    _rgbclkmask = _rgbmask | _clk_mask;

    for (int i = 0; i < 256; i++) {
        uint32_t set_m = 0;
        if (i & 0x04) set_m |= rgb_indiv_masks[0];
        if (i & 0x08) set_m |= rgb_indiv_masks[1];
        if (i & 0x10) set_m |= rgb_indiv_masks[2];
        if (i & 0x20) set_m |= rgb_indiv_masks[3];
        if (i & 0x40) set_m |= rgb_indiv_masks[4];
        if (i & 0x80) set_m |= rgb_indiv_masks[5];
        _expand_set[i] = set_m;
        _expand_clr[i] = (_rgbmask & ~set_m) | _clk_mask;
    }

    _addr_bank0_all = 0;
    _addr_bank1_all = 0;
    const HUB75_FastPin *addr_pins[5] = {&_pin_a, &_pin_b, &_pin_c, &_pin_d, &_pin_e};

    for (int i = 0; i < 5; i++) {
        if (addr_pins[i]->pin >= 0) {
            if (addr_pins[i]->pin < 32) {
                _addr_bank0_all |= addr_pins[i]->mask;
            } else {
                _addr_bank1_all |= addr_pins[i]->mask;
            }
        }
    }

    for (uint8_t r = 0; r < 32; r++) {
        uint32_t b0_set = 0;
        uint32_t b1_set = 0;
        for (int bit = 0; bit < 5; bit++) {
            if (addr_pins[bit]->pin >= 0 && (r & (1 << bit))) {
                if (addr_pins[bit]->pin < 32) {
                    b0_set |= addr_pins[bit]->mask;
                } else {
                    b1_set |= addr_pins[bit]->mask;
                }
            }
        }
        _addr_bank0_set[r] = b0_set;
        _addr_bank0_clr[r] = _addr_bank0_all & ~b0_set;
        _addr_bank1_set[r] = b1_set;
        _addr_bank1_clr[r] = _addr_bank1_all & ~b1_set;
    }

    _clk_phase_inverted = false;
    _latch_blanking_us = 2; // 2 мкс блокування гасіння
    _clk_delay_cycles = 50; // ~2.0 МГц бітбенг
    _shift_reverse = false;
    _lower_offset = 0; // За замовчуванням 0 (статичні вертикальні лінії та рамки ідеально рівні)
    _gptimer = nullptr;
    _timer_running = false;

    _current_font = HUB75_FONT_MEDIUM;
    _utf8_state = 0;
    _utf8_prefix = 0;

    _cpu_mhz = getCpuFrequencyMhz();
    if (_cpu_mhz == 0) _cpu_mhz = 240;

    calculateTimings();
}

void ESP32_HUB75_Matrix::calculateTimings() {
    _cpu_mhz = getCpuFrequencyMhz();
    if (_cpu_mhz == 0) _cpu_mhz = 240;

    // Розрахунок часу зсуву 1 рядка (_phys_width пікселів)
    uint32_t cycles_per_pixel = (_clk_delay_cycles * 2) + 25;
    _est_shift_us = ((uint32_t)_phys_width * cycles_per_pixel) / _cpu_mhz + 4;

    // Базовий час для площини 0: гарантовано перекриває час зсуву на 16 мкс
    uint16_t base_unit = _est_shift_us + 16;

    if (nPlanes == 3) {
        // 3 бітплейни (512 кольорів) -> надвисока частота оновлення ~90-100 Гц!
        // Повністю усуває ефект "бігучої хвилі розгортки зверху вниз"
        _plane_durations[0] = base_unit;
        _plane_durations[1] = base_unit * 2;
        _plane_durations[2] = base_unit * 4;
        _plane_durations[3] = 0;
    } else {
        // 4 бітплейни (4096 кольорів) -> частота оновлення ~70-75 Гц
        _plane_durations[0] = base_unit;
        _plane_durations[1] = (uint16_t)(base_unit * 1.7f);
        _plane_durations[2] = (uint16_t)(base_unit * 2.8f);
        _plane_durations[3] = (uint16_t)(base_unit * 4.5f);
    }
}

void ESP32_HUB75_Matrix::setTargetFPS(uint8_t fps) {
    if (fps < 20) fps = 20;
    if (fps > 60) fps = 60;
    _target_fps = fps;
    calculateTimings();
}

void ESP32_HUB75_Matrix::setPlanes(uint8_t planes) {
    if (planes == 3 || planes == 4) {
        nPlanes = planes;
        calculateTimings();
    }
}

void ESP32_HUB75_Matrix::setClkPhase(bool inverted) {
    _clk_phase_inverted = inverted;
    if (_clk_phase_inverted) {
        _pin_clk.set();
    } else {
        _pin_clk.clear();
    }
}

void ESP32_HUB75_Matrix::setLatchBlanking(uint16_t blanking_us) {
    _latch_blanking_us = blanking_us;
}

void ESP32_HUB75_Matrix::setClockDelayCycles(uint32_t cycles) {
    _clk_delay_cycles = cycles;
    calculateTimings();
}

void ESP32_HUB75_Matrix::setClockFrequency(uint32_t freq_hz) {
    if (freq_hz == 0) return;
    uint32_t cpu_freq = getCpuFrequencyMhz() * 1000000;
    _clk_delay_cycles = cpu_freq / (2 * freq_hz);
    if (_clk_delay_cycles < 15) _clk_delay_cycles = 15;
    calculateTimings();
}

void ESP32_HUB75_Matrix::setShiftReverse(bool reverse) {
    _shift_reverse = reverse;
}

void ESP32_HUB75_Matrix::setLowerHalfOffset(int8_t offset) {
    _lower_offset = offset;
}

void ESP32_HUB75_Matrix::setRotation(uint8_t r) {
    rotation = (r & 3);
    int16_t w_unrot = (_orientation == HUB75_HORIZONTAL) ? _phys_width : (_chain_length * 32);
    int16_t h_unrot = (_orientation == HUB75_HORIZONTAL) ? (nRows * 2) : 64;
    switch (rotation) {
    case 0:
    case 2:
        _width = w_unrot;
        _height = h_unrot;
        break;
    case 1:
    case 3:
        _width = h_unrot;
        _height = w_unrot;
        break;
    }
}

void ESP32_HUB75_Matrix::setOrientation(HUB75_Orientation orient) {
    _orientation = orient;
    setRotation(rotation);
}

void ESP32_HUB75_Matrix::setOrientation(uint8_t orient) {
    setOrientation((HUB75_Orientation)orient);
}

void ESP32_HUB75_Matrix::setChainLength(uint8_t chain_length) {
    if (chain_length > 0) {
        _chain_length = chain_length;
        setOrientation(_orientation);
    }
}

void ESP32_HUB75_Matrix::setPanelReverse(bool reverse) {
    _panel_reverse = reverse;
}

void ESP32_HUB75_Matrix::begin() {
    if (_timer_running) return;

    _row = 0;
    _plane = 0;
    calculateTimings();

    if (_clk_phase_inverted) {
        _pin_clk.set();
    } else {
        _pin_clk.clear();
    }

    shiftOutRow(0, 0);

#if !CONFIG_FREERTOS_UNICORE
    if (xPortGetCoreID() == 0) {
        startTimerOnCurrentCore();
    } else {
        esp_ipc_call_blocking(0, startTimerCore0_ipc, this);
    }
#else
    startTimerOnCurrentCore();
#endif
}

IRAM_ATTR void ESP32_HUB75_Matrix::startTimerOnCurrentCore() {
    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = 1000000, // 1 МГц (1 такт = 1 мкс)
        .intr_priority = 3,
        .flags = {
            .intr_shared = 0,
        }
    };

    esp_err_t err = gptimer_new_timer(&timer_config, &_gptimer);
    if (err != ESP_OK) return;

    gptimer_event_callbacks_t cbs = {
        .on_alarm = timerCallback,
    };
    err = gptimer_register_event_callbacks(_gptimer, &cbs, this);
    if (err != ESP_OK) return;

    _alarm_config.alarm_count = 10;
    _alarm_config.reload_count = 0;
    _alarm_config.flags.auto_reload_on_alarm = 0;

    err = gptimer_set_alarm_action(_gptimer, &_alarm_config);
    if (err != ESP_OK) return;

    err = gptimer_enable(_gptimer);
    if (err != ESP_OK) return;

    err = gptimer_start(_gptimer);
    if (err != ESP_OK) return;

    _timer_running = true;
}

void ESP32_HUB75_Matrix::stop() {
    if (_timer_running && _gptimer) {
        gptimer_stop(_gptimer);
        gptimer_disable(_gptimer);
        gptimer_del_timer(_gptimer);
        _gptimer = nullptr;
        _timer_running = false;
    }
    turnOE(true);
}

inline void IRAM_ATTR ESP32_HUB75_Matrix::turnOE(bool disable) {
    if (disable) {
        _pin_oe.set();
    } else {
        _pin_oe.clear();
    }
}

inline void IRAM_ATTR ESP32_HUB75_Matrix::pulseLatch() {
    _pin_lat.set();
    vk_delay_cycles(_clk_delay_cycles);
    _pin_lat.clear();
}

inline void IRAM_ATTR ESP32_HUB75_Matrix::setRowAddress(uint8_t r) {
    if (_addr_bank0_all) {
        GPIO.out_w1tc = _addr_bank0_clr[r];
        GPIO.out_w1ts = _addr_bank0_set[r];
    }
    if (_addr_bank1_all) {
        GPIO.out1_w1tc.val = _addr_bank1_clr[r];
        GPIO.out1_w1ts.val = _addr_bank1_set[r];
    }
}

IRAM_ATTR void ESP32_HUB75_Matrix::shiftOutRow(uint8_t row, uint8_t plane) {
    const uint8_t *ptr = &matrixbuff[1 - backindex][(row * 4 + plane) * _phys_width];
    const uint32_t clk_mask = _clk_mask;
    const uint32_t cycles = _clk_delay_cycles;
    const uint16_t w = _phys_width;

    if (!_clk_phase_inverted) {
        if (!_shift_reverse) {
            for (uint16_t x = 0; x < w; x++) {
                uint8_t b = ptr[x];
                GPIO.out_w1tc = _expand_clr[b];
                GPIO.out_w1ts = _expand_set[b];
                vk_delay_cycles(cycles);
                GPIO.out_w1ts = clk_mask;
                vk_delay_cycles(cycles);
            }
        } else {
            for (int32_t x = w - 1; x >= 0; x--) {
                uint8_t b = ptr[x];
                GPIO.out_w1tc = _expand_clr[b];
                GPIO.out_w1ts = _expand_set[b];
                vk_delay_cycles(cycles);
                GPIO.out_w1ts = clk_mask;
                vk_delay_cycles(cycles);
            }
        }
        GPIO.out_w1tc = clk_mask;
    } else {
        if (!_shift_reverse) {
            for (uint16_t x = 0; x < w; x++) {
                uint8_t b = ptr[x];
                GPIO.out_w1tc = _expand_clr[b] & ~clk_mask;
                GPIO.out_w1ts = _expand_set[b] | clk_mask;
                vk_delay_cycles(cycles);
                GPIO.out_w1tc = clk_mask;
                vk_delay_cycles(cycles);
            }
        } else {
            for (int32_t x = w - 1; x >= 0; x--) {
                uint8_t b = ptr[x];
                GPIO.out_w1tc = _expand_clr[b] & ~clk_mask;
                GPIO.out_w1ts = _expand_set[b] | clk_mask;
                vk_delay_cycles(cycles);
                GPIO.out_w1tc = clk_mask;
                vk_delay_cycles(cycles);
            }
        }
        GPIO.out_w1ts = clk_mask;
    }
}

IRAM_ATTR bool ESP32_HUB75_Matrix::handleInterrupt() {
    // 1. Негайне гасіння світлодіодів
    turnOE(true);

    // 2. Захисний інтервал перед защіпкою
    if (_latch_blanking_us > 0) {
        esp_rom_delay_us(_latch_blanking_us);
    }

    // 3. Перемикання рядків на початку нового рядка (plane 0)
    if (_plane == 0) {
        setRowAddress(_row);
        esp_rom_delay_us(1);
    }

    // 4. Защіпка щойно завантажених даних у драйвери MBI5124
    pulseLatch();

    // 5. Захисний інтервал після защіпки
    if (_latch_blanking_us > 0) {
        esp_rom_delay_us(_latch_blanking_us);
    }

    // 6. Увімкнення світлодіодів для поточної площини
    turnOE(false);

    uint16_t current_plane_duration = _plane_durations[_plane];

    // 7. Обчислення наступної площини і рядка
    uint8_t next_plane = _plane + 1;
    uint8_t next_row = _row;

    if (next_plane >= nPlanes) {
        next_plane = 0;
        next_row++;
        if (next_row >= nRows) {
            next_row = 0;
            if (swapflag) {
                backindex = 1 - backindex;
                swapflag = false;
            }
        }
    }

    _plane = next_plane;
    _row = next_row;

    // 8. Зсув даних для НАСТУПНОГО такту, поки світлодіоди світять
    uint32_t shift_start;
    asm volatile("rsr.ccount %0" : "=a"(shift_start));

    shiftOutRow(next_row, next_plane);

    uint32_t shift_end;
    asm volatile("rsr.ccount %0" : "=a"(shift_end));

    uint32_t shift_us = (shift_end - shift_start) / _cpu_mhz;

    // 9. Перезапуск таймера ПІСЛЯ зсуву на залишковий інтервал свічення:
    // Це на 100% запобігає колізіям та пропускам тактів
    uint32_t remaining_us = 4;
    if (current_plane_duration > (shift_us + 2)) {
        remaining_us = current_plane_duration - shift_us;
    }

    gptimer_set_raw_count(_gptimer, 0);
    _alarm_config.alarm_count = remaining_us;
    _alarm_config.reload_count = 0;
    _alarm_config.flags.auto_reload_on_alarm = 0;
    gptimer_set_alarm_action(_gptimer, &_alarm_config);

    return false;
}

void ESP32_HUB75_Matrix::drawPixel(int16_t x, int16_t y, uint16_t c) {
    if ((x < 0) || (x >= _width) || (y < 0) || (y >= _height))
        return;

    int16_t w_unrot = (_orientation == HUB75_HORIZONTAL) ? _phys_width : (_chain_length * 32);
    int16_t h_unrot = (_orientation == HUB75_HORIZONTAL) ? (nRows * 2) : 64;

    switch (rotation) {
    case 1:
        _swap_int16_t(x, y);
        x = w_unrot - 1 - x;
        break;
    case 2:
        x = w_unrot - 1 - x;
        y = h_unrot - 1 - y;
        break;
    case 3:
        _swap_int16_t(x, y);
        y = h_unrot - 1 - y;
        break;
    }

    int16_t x_phys = x;
    int16_t y_phys = y;

    if (_orientation == HUB75_HORIZONTAL) {
        if (_panel_reverse) {
            uint8_t p = x / 64;
            int16_t x_local = x % 64;
            p = (_chain_length - 1) - p;
            x_phys = p * 64 + x_local;
        }
    } else if (_orientation == HUB75_VERTICAL) {
        uint8_t p = x / 32;
        if (p >= _chain_length) return;
        if (_panel_reverse) {
            p = (_chain_length - 1) - p;
        }
        int16_t x_local = x % 32;
        int16_t y_local = y;
        // 90° поворот матриці 64x32 у вертикальне положення 32x64:
        // x_panel (довга сторона 0..63) відповідає y_local (0..63)
        // y_panel (коротка сторона 0..31) відповідає 31 - x_local (0..31)
        x_phys = p * 64 + y_local;
        y_phys = 31 - x_local;
    } else if (_orientation == HUB75_VERTICAL_FLIP) {
        uint8_t p = x / 32;
        if (p >= _chain_length) return;
        if (_panel_reverse) {
            p = (_chain_length - 1) - p;
        }
        int16_t x_local = x % 32;
        int16_t y_local = y;
        // 270° поворот матриці 64x32:
        x_phys = p * 64 + (63 - y_local);
        y_phys = x_local;
    }

    if (x_phys < 0 || x_phys >= _phys_width || y_phys < 0 || y_phys >= (nRows * 2))
        return;

    uint8_t r = c >> 12;
    uint8_t g = (c >> 7) & 0x0F;
    uint8_t b = (c >> 1) & 0x0F;

    if (nPlanes == 3) {
        r = (r + 1) >> 1; if (r > 7) r = 7;
        g = (g + 1) >> 1; if (g > 7) g = 7;
        b = (b + 1) >> 1; if (b > 7) b = 7;
    }

    uint8_t r_idx = y_phys;
    bool is_lower = false;
    if (r_idx >= nRows) {
        r_idx -= nRows;
        is_lower = true;
    }

    int16_t actual_x = x_phys;
    if (is_lower && _lower_offset != 0) {
        actual_x += _lower_offset;
        if (actual_x < 0 || actual_x >= _phys_width) return;
    }

    uint8_t *buf = matrixbuff[backindex];
    if (!buf) return;

    uint32_t row_stride = 4 * _phys_width;
    uint8_t *row_base = &buf[r_idx * row_stride + actual_x];

    if (!is_lower) {
        for (uint8_t p = 0; p < nPlanes; p++) {
            uint8_t val = row_base[p * _phys_width] & ~0x1C;
            if (r & (1 << p)) val |= 0x04;
            if (g & (1 << p)) val |= 0x08;
            if (b & (1 << p)) val |= 0x10;
            row_base[p * _phys_width] = val;
        }
    } else {
        for (uint8_t p = 0; p < nPlanes; p++) {
            uint8_t val = row_base[p * _phys_width] & ~0xE0;
            if (r & (1 << p)) val |= 0x20;
            if (g & (1 << p)) val |= 0x40;
            if (b & (1 << p)) val |= 0x80;
            row_base[p * _phys_width] = val;
        }
    }
}

void ESP32_HUB75_Matrix::fillScreen(uint16_t c) {
    if (c == 0x0000) {
        if (matrixbuff[backindex]) {
            memset(matrixbuff[backindex], 0, (size_t)_phys_width * nRows * 4);
        }
    } else {
        Adafruit_GFX::fillScreen(c);
    }
}

void ESP32_HUB75_Matrix::swapBuffers(bool copy) {
    if (matrixbuff[0] != matrixbuff[1]) {
        if (!_timer_running) {
            backindex = 1 - backindex;
            if (copy) {
                memcpy(matrixbuff[backindex], matrixbuff[1 - backindex], (size_t)_phys_width * nRows * 4);
            }
            return;
        }
        swapflag = true;
        uint32_t timeout_ms = 100;
        while (swapflag && timeout_ms > 0) {
            vTaskDelay(1);
            timeout_ms--;
        }
        if (copy) {
            memcpy(matrixbuff[backindex], matrixbuff[1 - backindex], (size_t)_phys_width * nRows * 4);
        }
    }
}

uint8_t *ESP32_HUB75_Matrix::backBuffer() {
    return matrixbuff[backindex];
}

void ESP32_HUB75_Matrix::dumpMatrix() {
    int buffsize = _phys_width * nRows * 4;
    Serial.println(F("\n// VKMatrix Frame Dump"));
    for (int i = 0; i < buffsize; i++) {
        if (matrixbuff[backindex][i] < 0x10) Serial.print('0');
        Serial.print(matrixbuff[backindex][i], HEX);
        Serial.print((i % 16 == 15) ? '\n' : ' ');
    }
    Serial.println();
}

void ESP32_HUB75_Matrix::xLine(int x0, int x1, int y, uint16_t color) {
    if (y < 0 || y >= _height) return;
    if (x0 > x1) _swap_int16_t(x0, x1);
    if (x0 < 0) x0 = 0;
    if (x1 > _width) x1 = _width;
    for (int x = x0; x < x1; x++) {
        drawPixel(x, y, color);
    }
}

void ESP32_HUB75_Matrix::ellipse(int x, int y, int rx, int ry, uint16_t color) {
    if (ry == 0) return;
    int oxr = rx;
    float f = float(rx) / ry;
    f *= f;
    for (int i = 0; i < ry + 1; i++) {
        float s = rx * rx - i * i * f;
        int xr = (int)sqrt(s <= 0 ? 0 : s);
        xLine(x - oxr, x - xr + 1, y + i, color);
        xLine(x + xr, x + oxr + 1, y + i, color);
        if (i) {
            xLine(x - oxr, x - xr + 1, y - i, color);
            xLine(x + xr, x + oxr + 1, y - i, color);
        }
        oxr = xr;
    }
}

void ESP32_HUB75_Matrix::fillEllipse(int x, int y, int rx, int ry, uint16_t color) {
    if (ry == 0) return;
    float f = float(rx) / ry;
    f *= f;
    for (int i = 0; i < ry + 1; i++) {
        float s = rx * rx - i * i * f;
        int xr = (int)sqrt(s <= 0 ? 0 : s);
        xLine(x - xr, x + xr + 1, y + i, color);
        if (i) {
            xLine(x - xr, x + xr + 1, y - i, color);
        }
    }
}

uint16_t ESP32_HUB75_Matrix::Color333(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0x7) << 13) | ((uint16_t)(r & 0x4) << 9) |
           ((uint16_t)(g & 0x7) << 8)  | ((uint16_t)(g & 0x6) << 4) |
           ((uint16_t)(b & 0x7) << 2)  | ((uint16_t)(b & 0x6) >> 1);
}

uint16_t ESP32_HUB75_Matrix::Color444(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF) << 12) | ((uint16_t)(r & 0x8) << 8) |
           ((uint16_t)(g & 0xF) << 7)  | ((uint16_t)(g & 0xC) << 3) |
           ((uint16_t)(b & 0xF) << 1)  | ((uint16_t)(b & 0x8) >> 3);
}

uint16_t ESP32_HUB75_Matrix::Color888(uint8_t r, uint8_t g, uint8_t b) {
    return ((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3);
}

uint16_t ESP32_HUB75_Matrix::Color888(uint8_t r, uint8_t g, uint8_t b, bool gflag) {
    if (gflag) {
        r = gamma_table[r];
        g = gamma_table[g];
        b = gamma_table[b];
        return Color444(r, g, b);
    }
    return Color888(r, g, b);
}

uint16_t ESP32_HUB75_Matrix::ColorHSV(long hue, uint8_t sat, uint8_t val, bool gflag) {
    uint8_t r, g, b, lo;
    uint16_t s1, v1;

    hue %= 1536;
    if (hue < 0) hue += 1536;
    lo = hue & 255;

    switch (hue >> 8) {
    case 0: r = 255;      g = lo;       b = 0;        break;
    case 1: r = 255 - lo; g = 255;      b = 0;        break;
    case 2: r = 0;        g = 255;      b = lo;       break;
    case 3: r = 0;        g = 255 - lo; b = 255;      break;
    case 4: r = lo;       g = 0;        b = 255;      break;
    default:r = 255;      g = 0;        b = 255 - lo; break;
    }

    s1 = sat + 1;
    r = 255 - (((255 - r) * s1) >> 8);
    g = 255 - (((255 - g) * s1) >> 8);
    b = 255 - (((255 - b) * s1) >> 8);

    v1 = val + 1;
    if (gflag) {
        r = gamma_table[(r * v1) >> 8];
        g = gamma_table[(g * v1) >> 8];
        b = gamma_table[(b * v1) >> 8];
        return Color444(r, g, b);
    } else {
        r = (r * v1) >> 12;
        g = (g * v1) >> 12;
        b = (b * v1) >> 12;
        return Color444(r, g, b);
    }
}

// ==============================================================
// Підтримка трьох розмірів шрифтів (Латиниця + Українська + Символи)
// ==============================================================
void ESP32_HUB75_Matrix::setFont(HUB75_FontSize size) {
    if (size >= HUB75_FONT_SMALL && size <= HUB75_FONT_LARGE) {
        _current_font = size;
        gfxFont = nullptr;
    }
}

void ESP32_HUB75_Matrix::setFont(uint8_t size) {
    setFont((HUB75_FontSize)size);
}

void ESP32_HUB75_Matrix::setFont(const GFXfont *f) {
    Adafruit_GFX::setFont(f);
}

uint8_t ESP32_HUB75_Matrix::decode_utf8(uint8_t c) {
    if (_utf8_state == 0) {
        if (c < 0x80) {
            return c; // Звичайний ASCII 0..127
        } else if (c == 0xC2) {
            _utf8_prefix = c;
            _utf8_state = 1;
            return 0;
        } else if (c >= 0xD0 && c <= 0xD2) {
            _utf8_prefix = c;
            _utf8_state = 1;
            return 0;
        }
        return 0;
    } else if (_utf8_state == 1) {
        _utf8_state = 0;
        uint8_t p = _utf8_prefix;
        if (p == 0xC2) {
            if (c == 0xB0) return 0xB0; // Градус '°'
            return c;
        } else if (p == 0xD0) {
            if (c == 0x81) return 0xA8;
            if (c == 0x84) return 0xAA; // Є
            if (c == 0x86) return 0xB2; // І
            if (c == 0x87) return 0xAF; // Ї
            if (c >= 0x90 && c <= 0xBF) return (uint8_t)(c + 0x30); // А..Я, а..п
        } else if (p == 0xD1) {
            if (c >= 0x80 && c <= 0x8F) return (uint8_t)(c + 0x70); // р..я
            if (c == 0x91) return 0xB8;
            if (c == 0x94) return 0xBA; // є
            if (c == 0x96) return 0xB3; // і
            if (c == 0x97) return 0xBF; // ї
        } else if (p == 0xD2) {
            if (c == 0x90) return 0xA5; // Ґ
            if (c == 0x91) return 0xB4; // ґ
        }
        return 0;
    }
    _utf8_state = 0;
    return 0;
}

uint8_t ESP32_HUB75_Matrix::getCharWidth(uint8_t code) const {
    if (_current_font == HUB75_FONT_SMALL) {
        return pgm_read_byte(&hub75_font_small_w[code]);
    } else if (_current_font == HUB75_FONT_MEDIUM) {
        return pgm_read_byte(&hub75_font_medium_w[code]);
    } else {
        return pgm_read_byte(&hub75_font_large_w[code]);
    }
}

int16_t ESP32_HUB75_Matrix::getTextHeight() const {
    if (gfxFont != nullptr) {
        return gfxFont->yAdvance;
    }
    if (_current_font == HUB75_FONT_SMALL) return 8;
    if (_current_font == HUB75_FONT_MEDIUM) return 16;
    return 24; // HUB75_FONT_LARGE
}

int16_t ESP32_HUB75_Matrix::getTextWidth(const char *text) {
    if (!text) return 0;
    int16_t total_w = 0;
    const uint8_t *ptr = (const uint8_t *)text;

    if (gfxFont != nullptr) {
        uint8_t state = 0;
        uint8_t prefix = 0;
        while (*ptr) {
            uint8_t c = *ptr++;
            uint8_t code = 0;
            if (state == 0) {
                if (c < 0x80) {
                    code = c;
                } else if (c >= 0xD0 && c <= 0xD2) {
                    prefix = c;
                    state = 1;
                    continue;
                }
            } else {
                state = 0;
                if (prefix == 0xD0) {
                    if (c == 0x86) code = 0xC2; // І (Укр)
                    else if (c == 0x87) code = 0xC4; // Ї (Укр)
                    else if (c == 0x84) code = 0xC6; // Є (Укр)
                    else if (c >= 0x90 && c <= 0xBF) code = c; // А..Я, а..п
                } else if (prefix == 0xD1) {
                    if (c == 0x91) code = 0xC1;
                    else if (c == 0x96) code = 0xC3; // і (Укр)
                    else if (c == 0x97) code = 0xC5; // ї (Укр)
                    else if (c == 0x94) code = 0xC7; // є (Укр)
                    else if (c >= 0x80 && c <= 0x8F) code = c; // р..я
                } else if (prefix == 0xD2) {
                    if (c == 0x90) code = 0xC8;      // Ґ (Укр)
                    else if (c == 0x91) code = 0xC9; // ґ (Укр)
                }
            }
            if (code >= gfxFont->first && code <= gfxFont->last) {
                GFXglyph *glyph = gfxFont->glyph + (code - gfxFont->first);
                total_w += pgm_read_byte(&glyph->xAdvance);
            }
        }
        return total_w;
    }

    uint8_t state = 0;
    uint8_t prefix = 0;
    while (*ptr) {
        uint8_t c = *ptr++;
        uint8_t code = 0;
        if (state == 0) {
            if (c < 0x80) {
                code = c;
            } else if (c == 0xC2 || (c >= 0xD0 && c <= 0xD2)) {
                prefix = c;
                state = 1;
                continue;
            }
        } else {
            state = 0;
            if (prefix == 0xC2) {
                if (c == 0xB0) code = 0xB0;
                else code = c;
            } else if (prefix == 0xD0) {
                if (c == 0x81) code = 0xA8;
                else if (c == 0x84) code = 0xAA; // Є
                else if (c == 0x86) code = 0xB2; // І
                else if (c == 0x87) code = 0xAF; // Ї
                else if (c >= 0x90 && c <= 0xBF) code = (uint8_t)(c + 0x30); // А..Я, а..п
            } else if (prefix == 0xD1) {
                if (c >= 0x80 && c <= 0x8F) code = (uint8_t)(c + 0x70); // р..я
                else if (c == 0x91) code = 0xB8;
                else if (c == 0x94) code = 0xBA; // є
                else if (c == 0x96) code = 0xB3; // і
                else if (c == 0x97) code = 0xBF; // ї
            } else if (prefix == 0xD2) {
                if (c == 0x90) code = 0xA5; // Ґ
                else if (c == 0x91) code = 0xB4; // ґ
            }
        }
        if (code > 0) {
            total_w += getCharWidth(code) + 1;
        }
    }
    return (total_w > 0) ? (total_w - 1) : 0;
}

int16_t ESP32_HUB75_Matrix::getTextWidth(const String &text) {
    return getTextWidth(text.c_str());
}

void ESP32_HUB75_Matrix::drawCenteredText(int16_t y, const char *text, int32_t color) {
    if (!text) return;
    int16_t w = getTextWidth(text);
    int16_t x = (_width - w) / 2;
    if (x < 0) x = 0;
    if (color >= 0) setTextColor((uint16_t)color);
    setCursor(x, y);
    print(text);
}

void ESP32_HUB75_Matrix::drawCenteredText(int16_t y, const String &text, int32_t color) {
    drawCenteredText(y, text.c_str(), color);
}

void ESP32_HUB75_Matrix::drawCharCustom(int16_t x, int16_t y, uint8_t c, uint16_t color, uint16_t bg, HUB75_FontSize font_size) {
    bool draw_bg = (bg != color);

    if (font_size == HUB75_FONT_SMALL) {
        uint8_t w = pgm_read_byte(&hub75_font_small_w[c]);
        for (int8_t row = 0; row < 8; row++) {
            uint8_t line = pgm_read_byte(&hub75_font_small[c][row]);
            for (int8_t col = 0; col < w; col++) {
                if (line & (0x80 >> col)) {
                    drawPixel(x + col, y + row, color);
                } else if (draw_bg) {
                    drawPixel(x + col, y + row, bg);
                }
            }
            if (draw_bg) {
                drawPixel(x + w, y + row, bg);
            }
        }
    } else if (font_size == HUB75_FONT_MEDIUM) {
        uint8_t w = pgm_read_byte(&hub75_font_medium_w[c]);
        for (int8_t row = 0; row < 16; row++) {
            uint16_t line = pgm_read_word(&hub75_font_medium[c][row]);
            for (int8_t col = 0; col < w; col++) {
                if (line & (0x8000 >> col)) {
                    drawPixel(x + col, y + row, color);
                } else if (draw_bg) {
                    drawPixel(x + col, y + row, bg);
                }
            }
            if (draw_bg) {
                drawPixel(x + w, y + row, bg);
            }
        }
    } else if (font_size == HUB75_FONT_LARGE) {
        uint8_t w = pgm_read_byte(&hub75_font_large_w[c]);
        for (int8_t row = 0; row < 24; row++) {
            uint16_t line = pgm_read_word(&hub75_font_large[c][row]);
            for (int8_t col = 0; col < w; col++) {
                if (line & (0x8000 >> col)) {
                    drawPixel(x + col, y + row, color);
                } else if (draw_bg) {
                    drawPixel(x + col, y + row, bg);
                }
            }
            if (draw_bg) {
                drawPixel(x + w, y + row, bg);
            }
        }
    }
}

size_t ESP32_HUB75_Matrix::write(uint8_t c) {
    if (c == '\r') {
        cursor_x = 0;
        return 1;
    }
    if (c == '\n') {
        cursor_x = 0;
        cursor_y += getTextHeight();
        return 1;
    }

    if (gfxFont != nullptr) {
        uint8_t code = 0;
        if (_utf8_state == 0) {
            if (c < 0x80) {
                code = c;
            } else if (c >= 0xD0 && c <= 0xD2) {
                _utf8_prefix = c;
                _utf8_state = 1;
                return 1;
            }
        } else {
            _utf8_state = 0;
            if (_utf8_prefix == 0xD0) {
                if (c == 0x86) code = 0xC2; // І (Укр)
                else if (c == 0x87) code = 0xC4; // Ї (Укр)
                else if (c == 0x84) code = 0xC6; // Є (Укр)
                else if (c >= 0x90 && c <= 0xBF) code = c; // А..Я, а..п
            } else if (_utf8_prefix == 0xD1) {
                if (c == 0x91) code = 0xC1;
                else if (c == 0x96) code = 0xC3; // і (Укр)
                else if (c == 0x97) code = 0xC5; // ї (Укр)
                else if (c == 0x94) code = 0xC7; // є (Укр)
                else if (c >= 0x80 && c <= 0x8F) code = c; // р..я
            } else if (_utf8_prefix == 0xD2) {
                if (c == 0x90) code = 0xC8;      // Ґ (Укр)
                else if (c == 0x91) code = 0xC9; // ґ (Укр)
            }
        }

        if (code == 0) return 1;

        if (code >= gfxFont->first && code <= gfxFont->last) {
            GFXglyph *glyph = gfxFont->glyph + (code - gfxFont->first);
            uint8_t w = pgm_read_byte(&glyph->width), h = pgm_read_byte(&glyph->height);
            uint8_t xa = pgm_read_byte(&glyph->xAdvance);
            if (wrap && ((cursor_x + xa) > _width)) {
                cursor_x = 0;
                cursor_y += pgm_read_byte(&gfxFont->yAdvance);
            }

            uint16_t bo = pgm_read_word(&glyph->bitmapOffset);
            uint8_t *bitmap = (uint8_t *)gfxFont->bitmap;
            int8_t xo = (int8_t)pgm_read_byte(&glyph->xOffset), yo = (int8_t)pgm_read_byte(&glyph->yOffset);
            uint8_t bits = 0, bit = 0;

            for (uint8_t yy = 0; yy < h; yy++) {
                for (uint8_t xx = 0; xx < w; xx++) {
                    if (!(bit++ & 7)) {
                        bits = pgm_read_byte(&bitmap[bo++]);
                    }
                    if (bits & 0x80) {
                        drawPixel(cursor_x + xo + xx, cursor_y + yo + yy, textcolor);
                    }
                    bits <<= 1;
                }
            }
            cursor_x += xa;
        }
        return 1;
    }

    if (textsize_x > 1 || textsize_y > 1) {
        if (wrap && ((cursor_x + textsize_x * 6) > _width)) {
            cursor_x = 0;
            cursor_y += textsize_y * 8;
        }
        drawChar(cursor_x, cursor_y, c, textcolor, textbgcolor, textsize_x, textsize_y);
        cursor_x += textsize_x * 6;
        return 1;
    }

    uint8_t code = decode_utf8(c);
    if (code == 0) {
        return 1; // Чекаємо на наступний байт UTF-8
    }

    uint8_t char_w = getCharWidth(code);
    int16_t char_h = getTextHeight();

    if (wrap && ((cursor_x + char_w) > _width)) {
        cursor_x = 0;
        cursor_y += char_h;
    }

    drawCharCustom(cursor_x, cursor_y, code, textcolor, textbgcolor, _current_font);
    cursor_x += char_w + 1;

    return 1;
}
