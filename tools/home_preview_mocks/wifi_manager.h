#pragma once
#include <string>
enum class WifiPowerSaveLevel { LOW_POWER, BALANCED, PERFORMANCE };
class WifiManager {
public:
    static WifiManager &GetInstance() { static WifiManager w; return w; }
    bool IsConnected() const { return true; }
    int GetRssi() const { return -55; }
    std::string GetIpAddress() const { return "192.168.1.50"; }
    std::string GetSsid() const { return "HomeWiFi"; }
    void SetPowerSaveLevel(WifiPowerSaveLevel) {}
};
