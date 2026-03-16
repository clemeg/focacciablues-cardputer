#pragma once

#include <cstdint>
#include <cstring>
#include <map>
#include <string>

// In-memory Preferences mock
class Preferences {
public:
    bool begin(const char* ns, bool readOnly = false) {
        (void)ns; (void)readOnly;
        return true;
    }
    void end() {}

    uint8_t getUChar(const char* key, uint8_t def = 0) {
        auto it = _data.find(key);
        return it != _data.end() ? (uint8_t)it->second : def;
    }
    float getFloat(const char* key, float def = 0.0f) {
        auto it = _fdata.find(key);
        return it != _fdata.end() ? it->second : def;
    }
    bool getBool(const char* key, bool def = false) {
        auto it = _data.find(key);
        return it != _data.end() ? (bool)it->second : def;
    }
    uint32_t getUInt(const char* key, uint32_t def = 0) {
        auto it = _data.find(key);
        return it != _data.end() ? (uint32_t)it->second : def;
    }

    void putUChar(const char* key, uint8_t val) { _data[key] = val; }
    void putFloat(const char* key, float val) { _fdata[key] = val; }
    void putBool(const char* key, bool val) { _data[key] = val ? 1 : 0; }
    void putUInt(const char* key, uint32_t val) { _data[key] = val; }

private:
    std::map<std::string, uint64_t> _data;
    std::map<std::string, float> _fdata;
};
