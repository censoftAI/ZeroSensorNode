#ifndef WIFI_HPP
#define WIFI_HPP

#include <Arduino.h>
#include <ArduinoJson.h>
#include <vector>

#ifdef ESP8266
#include <ESP8266WiFi.h>
#elif ESP32
#include <WiFi.h>
#endif

#include "config.hpp"

class WiFiManager
{
public:
    WiFiManager(Config &_config) : m_config(_config) {}

    // 토큰을 받아 WiFi 명령어를 파싱하고 처리하는 함수
    void parseCmd(std::vector<String> &tokens, JsonDocument &_res_doc);

private:
    Config &m_config;

    void cmdConnect(JsonDocument &_res_doc);
    void cmdDisconnect(JsonDocument &_res_doc);
    void cmdStatus(JsonDocument &_res_doc);
    void cmdScan(JsonDocument &_res_doc);
};

#endif // WIFI_HPP
