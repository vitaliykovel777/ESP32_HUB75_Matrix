#include <Arduino.h>
#include <ESP32_HUB75_Matrix.h>
#include <FontsUA/TimesNRCyr10.h>
#include <FontsUA/Bahamas14.h>

// Піни панелі HUB75
#define P_A    32
#define P_B    17
#define P_C    33
#define P_D    16
#define P_E    5
#define P_CLK  0 
#define P_LAT  2 
#define P_OE   4

uint8_t rgbpins[6] = {27, 26, 14, 12, 25, 15};
ESP32_HUB75_Matrix matrix(P_A, P_B, P_C, P_D, P_E, P_CLK, P_LAT, P_OE, true, 128, 64, 1, rgbpins);

void setup() {
    matrix.begin();
    matrix.fillScreen(0);
    
    // 1. Вбудований шрифт матриці
    matrix.setFont(HUB75_FONT_MEDIUM);
    matrix.drawCenteredText(2, "ВІТАЄМО ВАС!", matrix.Color333(7, 7, 7));

    // 2. Українізований пропорційний Adafruit GFX шрифт Times New Roman
    matrix.setFont(&TimesNRCyr10pt8b);
    matrix.drawCenteredText(28, "ВНЕСІТЬ КОШТИ", matrix.Color333(7, 7, 0));

    // 3. Українізований гарний шрифт Bahamas з повним українським алфавітом
    matrix.setFont(&Bahamas14pt8b);
    matrix.drawCenteredText(52, "Їжак, Єнот, Ґанок", matrix.Color333(0, 7, 7));

    matrix.swapBuffers();
}

void loop() {
    // Демонстраційний статичний екран
}
