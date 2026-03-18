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

    uint16_t getUShort(const char* key, uint16_t def = 0) {
        auto it = _data.find(key);
        return it != _data.end() ? (uint16_t)it->second : def;
    }

    size_t getString(const char* key, char* buf, size_t maxLen) {
        auto it = _sdata.find(key);
        if (it != _sdata.end()) {
            strncpy(buf, it->second.c_str(), maxLen - 1);
            buf[maxLen - 1] = '\0';
            return it->second.length();
        }
        return 0;
    }

    void putString(const char* key, const char* val) { _sdata[key] = val; }
    void putUChar(const char* key, uint8_t val) { _data[key] = val; }
    void putFloat(const char* key, float val) { _fdata[key] = val; }
    void putBool(const char* key, bool val) { _data[key] = val ? 1 : 0; }
    void putUInt(const char* key, uint32_t val) { _data[key] = val; }
    void putUShort(const char* key, uint16_t val) { _data[key] = val; }

private:
    std::map<std::string, uint64_t> _data;
    std::map<std::string, float> _fdata;
    std::map<std::string, std::string> _sdata;
};
