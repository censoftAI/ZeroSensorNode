#include "wifi.hpp"

void WiFiManager::parseCmd(std::vector<String> &tokens, JsonDocument &_res_doc)
{
    int tokenCount = tokens.size();
    // tokens[0] = "wifi"

    if (tokenCount < 2)
    {
        _res_doc["result"] = "fail";
        _res_doc["ms"] = "need sub command";
        return;
    }

    String subCmd = tokens[1];

    if (subCmd == "set")
    {
        // wifi set <key> <value>
        if (tokenCount < 4)
        {
            _res_doc["result"] = "fail";
            _res_doc["ms"] = "usage: wifi set <ssid|password> <value>";
            return;
        }

        String key = tokens[2];
        String value = tokens[3];

        if (key == "ssid")
        {
            m_config.set("wifi_ssid", value);
            _res_doc["result"] = "ok";
            _res_doc["ms"] = "wifi_ssid saved";
        }
        else if (key == "password")
        {
            m_config.set("wifi_pass", value);
            _res_doc["result"] = "ok";
            _res_doc["ms"] = "wifi_pass saved";
        }
        else
        {
            _res_doc["result"] = "fail";
            _res_doc["ms"] = "unknown wifi key: " + key;
        }
    }
    else if (subCmd == "connect")
    {
        cmdConnect(_res_doc);
    }
    else if (subCmd == "disconnect")
    {
        cmdDisconnect(_res_doc);
    }
    else if (subCmd == "status")
    {
        cmdStatus(_res_doc);
    }
    else if (subCmd == "scan")
    {
        cmdScan(_res_doc);
    }
    else
    {
        _res_doc["result"] = "fail";
        _res_doc["ms"] = "unknown wifi sub command: " + subCmd;
    }
}

void WiFiManager::cmdConnect(JsonDocument &_res_doc)
{
    String ssid = m_config.get<String>("ssid", "");
    String pass = m_config.get<String>("password", "");

    if (ssid.isEmpty())
    {
        _res_doc["result"] = "fail";
        _res_doc["ms"] = "wifi_ssid not set";
        return;
    }

    Serial.println("[WiFi] Connecting to " + ssid + " ...");

    WiFi.disconnect(true);
    delay(100);

    if (pass.isEmpty())
    {
        WiFi.begin(ssid.c_str()); // open network
    }
    else
    {
        WiFi.begin(ssid.c_str(), pass.c_str());
    }

    // 최대 10초 대기
    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED)
    {
        if (millis() - startTime > 10000)
        {
            _res_doc["result"] = "fail";
            _res_doc["ms"] = "wifi connect timeout";
            Serial.println("[WiFi] Connect timeout");
            return;
        }
        delay(100);
    }

    _res_doc["result"] = "ok";
    _res_doc["ms"] = "wifi connected";
    _res_doc["ip"] = WiFi.localIP().toString();
    Serial.println("[WiFi] Connected. IP: " + WiFi.localIP().toString());
}

void WiFiManager::cmdDisconnect(JsonDocument &_res_doc)
{
    WiFi.disconnect(true);
    _res_doc["result"] = "ok";
    _res_doc["ms"] = "wifi disconnected";
    Serial.println("[WiFi] Disconnected");
}

void WiFiManager::cmdStatus(JsonDocument &_res_doc)
{
    _res_doc["result"] = "ok";

    wl_status_t status = WiFi.status();
    String statusStr;

    switch (status)
    {
    case WL_CONNECTED:
        statusStr = "connected";
        break;
    case WL_DISCONNECTED:
        statusStr = "disconnected";
        break;
    case WL_CONNECT_FAILED:
        statusStr = "connect_failed";
        break;
    case WL_IDLE_STATUS:
        statusStr = "idle";
        break;
    case WL_NO_SSID_AVAIL:
        statusStr = "no_ssid";
        break;
    default:
        statusStr = "unknown(" + String((int)status) + ")";
        break;
    }

    _res_doc["status"] = statusStr;
    _res_doc["ssid"] = m_config.get<String>("wifi_ssid", "");

    if (status == WL_CONNECTED)
    {
        _res_doc["ip"] = WiFi.localIP().toString();
        _res_doc["mac"] = WiFi.macAddress();
        _res_doc["rssi"] = WiFi.RSSI();
    }
}

void WiFiManager::cmdScan(JsonDocument &_res_doc)
{
    Serial.println("[WiFi] Scanning ...");

    int networkCount = WiFi.scanNetworks();

    if (networkCount == WIFI_SCAN_FAILED)
    {
        _res_doc["result"] = "fail";
        _res_doc["ms"] = "scan failed";
        return;
    }

    _res_doc["result"] = "ok";
    _res_doc["count"] = networkCount;

    JsonArray networks = _res_doc["networks"].to<JsonArray>();

    for (int i = 0; i < networkCount; i++)
    {
        JsonObject net = networks.add<JsonObject>();
        net["ssid"] = WiFi.SSID(i);
        net["rssi"] = WiFi.RSSI(i);
        net["open"] = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
    }

    WiFi.scanDelete(); // 스캔 결과 메모리 해제
    Serial.println("[WiFi] Scan done. Found " + String(networkCount) + " networks");
}
