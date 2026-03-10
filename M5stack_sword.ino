#include <M5Unified.h>
#include <Wire.h>
#include <FaBoColor_S11059.h>
#include <Adafruit_NeoPixel.h>

#define PIN1 26
#define PIN2 19
#define NUMPIXELS 30

Adafruit_NeoPixel pixels1(NUMPIXELS, PIN1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel pixels2(NUMPIXELS, PIN2, NEO_GRB + NEO_KHZ800);

FaBoColor sensor;

// --- キャリブレーション値（現場の白い紙で実測して上書き） ---
int r_min = 0;   int r_max = 539;
int g_min = 0;   int g_max = 646;
int b_min = 0;   int b_max = 341;

unsigned long colorReadTime = 0;
long displayDuration = 5000;
uint32_t heldColor;

struct HsvColor {
    float h, s, v;
};

// AI生成の変換ロジックをベースに使用
HsvColor rgbToHsv(int r, int g, int b) {
    HsvColor hsv;
    float r_f = r / 255.0, g_f = g / 255.0, b_f = b / 255.0;
    float max_val = max(r_f, max(g_f, b_f)), min_val = min(r_f, min(g_f, b_f));
    float diff = max_val - min_val;
    hsv.v = max_val;
    if (max_val == 0.0) {
        hsv.s = 0; hsv.h = 0;
    } else {
        hsv.s = diff / max_val;
        if (diff == 0.0) hsv.h = 0;
        else if (max_val == r_f) hsv.h = 60.0 * ((g_f - b_f) / diff);
        else if (max_val == g_f) hsv.h = 60.0 * ((b_f - r_f) / diff) + 120.0;
        else hsv.h = 60.0 * ((r_f - g_f) / diff) + 240.0;
        if (hsv.h < 0.0) hsv.h += 360.0;
    }
    return hsv;
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    sensor.begin();

    pixels1.begin();
    pixels2.begin();
    pixels1.setBrightness(100);
    pixels2.setBrightness(100);

    M5.Lcd.setTextSize(2);
    M5.Lcd.println("Sword Ready");
}

void loop() {
    M5.update();
    unsigned long currentTime = millis();

    if (M5.BtnA.wasPressed()) {
        uint16_t r_raw, g_raw, b_raw, i_raw;
        sensor.readRGBI(&r_raw, &g_raw, &b_raw, &i_raw);

        // 0-255へスケーリング
        int r_neo = constrain(map(r_raw, r_min, r_max, 0, 255), 0, 255);
        int g_neo = constrain(map(g_raw, g_min, g_max, 0, 255), 0, 255);
        int b_neo = constrain(map(b_raw, b_min, b_max, 0, 255), 0, 255);

        HsvColor hsv = rgbToHsv(r_neo, g_neo, b_neo);

        // デバッグ用表示
        M5.Lcd.fillScreen(BLACK);
        M5.Lcd.setCursor(0, 0);
        M5.Lcd.printf("H:%.0f S:%.2f V:%.2f\n", hsv.h, hsv.s, hsv.v);

        // --- 判定ロジック：環境に合わせてしきい値を手動調整 ---
        if (hsv.v < 0.15) {
            heldColor = pixels1.Color(10, 0, 25); // 明度が低い場合は黒(藍色)
        } else if (hsv.s < 0.15) {
            heldColor = pixels1.Color(128, 128, 128); // 彩度が低い場合は白判定
        } else {
            float hue = hsv.h;
            // Hue(色相)の範囲を実物を見ながら微調整
            if (hue < 15 || hue >= 345)      heldColor = pixels1.Color(255, 0, 0);   
            else if (hue < 45)               heldColor = pixels1.Color(255, 128, 0); 
            else if (hue < 70)               heldColor = pixels1.Color(255, 255, 0); 
            else if (hue < 160)              heldColor = pixels1.Color(0, 255, 0);   
            else if (hue < 200)              heldColor = pixels1.Color(0, 255, 255); 
            else if (hue < 290)              heldColor = pixels1.Color(0, 0, 255); // 青の範囲が狭かったので280から290に広げた
            else                             heldColor = pixels1.Color(200, 0, 255); 
        }
        colorReadTime = currentTime;
    }

    // 指定時間（displayDuration）だけ点灯
    if (colorReadTime != 0 && (currentTime - colorReadTime < displayDuration)) {
        pixels1.fill(heldColor);
        pixels2.fill(heldColor);
    } else {
        colorReadTime = 0;
        pixels1.clear();
        pixels2.clear();
    }
    pixels1.show();
    pixels2.show();
}