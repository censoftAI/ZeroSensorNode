#include <Arduino.h>

#ifdef ESP8266
#include <ESP8266WiFi.h>
#elif ESP32
#include <WiFi.h>
#include <vector>
#endif

#include <TaskScheduler.h>
#include <ArduinoJson.h>

// 네오픽셀 라이브러리 추가
#if defined(TENSTARC3)
#include <Adafruit_NeoPixel.h>
#define NEOPIXEL_PIN 8
#define NUMPIXELS    1
Adafruit_NeoPixel pixels(NUMPIXELS, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);
#endif

#include "config.hpp"
#include "wifi.hpp"
#include "etc.hpp"

Scheduler g_ts;
Config g_config;
WiFiManager g_wifi(g_config);

extern String parseCmd(String _strLine);

// 빌트인 LED 및 핀 정의
#if defined(TENSTARC3)
#undef BUILTIN_LED
#define BUILTIN_LED 8 // 네오픽셀과 공유하거나 사용 안 함
#else
#if not defined(BUILTIN_LED)
    #if defined(LOLIN_D32) | defined(LOLIN_D32_PRO)
    #elif defined(WROVER_KIT)
    #define BUILTIN_LED 5
    #elif defined(SEED_XIAO_ESP32C3)
    #define BUILTIN_LED D10
    #endif
#endif
#endif

// LED/네오픽셀 제어 태스크 수정
Task task_LedBlink(500, TASK_FOREVER, []()
              {
#if defined(TENSTARC3)
                  if (WiFi.status() == WL_CONNECTED) {
                      // 와이파이 접속됨: 파란색 고정 (깜빡임 중지 효과)
                      pixels.setPixelColor(0, pixels.Color(0, 0, 255)); 
                      pixels.show();
                  } else {
                      // 와이파이 미연결: 빨간색으로 깜빡임
                      static bool state = false;
                      state = !state;
                      if (state) pixels.setPixelColor(0, pixels.Color(255, 0, 0));
                      else pixels.clear();
                      pixels.show();
                  }
#else
                  // 일반 보드: 빌트인 LED 깜빡임
                  digitalWrite(BUILTIN_LED, !digitalRead(BUILTIN_LED));
#endif
              }, &g_ts, true);

Task task_Cmd(100, TASK_FOREVER, []()
              {
    if (Serial.available() > 0)
    {
        String _strLine = Serial.readStringUntil('\n');
        _strLine.trim();
        Serial.println(parseCmd(_strLine));
    } }, &g_ts, true);

void setup()
{
#if defined(TENSTARC3)
    pixels.begin();
    pixels.setBrightness(50);
    pixels.show(); // 초기화
#else
    pinMode(BUILTIN_LED, OUTPUT);
    digitalWrite(BUILTIN_LED, HIGH);
#endif

    Serial.begin(115200);
    g_config.load();
    delay(250);

    Serial.println(":-]");
    Serial.printf("Board: %s\n", ARDUINO_BOARD);

    // WiFi 자동 연결 시도
    {
        int autoConnect = g_config.get<int>("auto_connect", 0);
        String ssid = g_config.get<String>("ssid", "");
        if (autoConnect && !ssid.isEmpty())
        {
            JsonDocument dummy;
            std::vector<String> tokens = {"wifi", "connect"};
            g_wifi.parseCmd(tokens, dummy);
        }
    }

    g_ts.startNow();
}

void loop()
{
  g_ts.execute();
}