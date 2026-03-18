#pragma once

#include "Arduino.h"
#include <cstdio>
#include <cstring>
#include <sys/stat.h>

// SD card simulation — maps /cardputer-sos/* to sdcard/cardputer-sos/* in repo
// This allows the simulator to read SD map/city binary files

#define FILE_READ  0
#define FILE_WRITE 1

class SimFile {
    FILE* _fp = nullptr;
    long _size = 0;
    char _name[64] = "";
public:
    SimFile() {}
    SimFile(FILE* fp) : _fp(fp) {
        if (_fp) {
            long pos = ftell(_fp);
            fseek(_fp, 0, SEEK_END);
            _size = ftell(_fp);
            fseek(_fp, pos, SEEK_SET);
        }
    }
    operator bool() const { return _fp != nullptr; }
    size_t size() const { return (size_t)_size; }
    const char* name() const { return _name; }
    SimFile openNextFile() { return SimFile(); } // stub for directory listing

    // Reading
    size_t read(uint8_t* buf, size_t len) {
        if (!_fp) return 0;
        return fread(buf, 1, len, _fp);
    }

    // Writing
    void println(const char* s) { if (_fp) fprintf(_fp, "%s\n", s); }
    void printf(const char* fmt, ...) {
        if (!_fp) return;
        va_list args;
        va_start(args, fmt);
        vfprintf(_fp, fmt, args);
        va_end(args);
    }
    void flush() { if (_fp) fflush(_fp); }
    void close() { if (_fp) { fclose(_fp); _fp = nullptr; } }
};

#define File SimFile

class SPIClass;

class SDClass {
    char _basePath[256] = "";
public:
    // Accept any begin() signature
    bool begin(int cs = -1, ...) {
        // Find the sdcard/ directory relative to CWD or one level up
        struct stat st;
        // Try various relative paths (sim may run from different CWDs)
        const char* tries[] = {
            "sdcard", "../sdcard", "../../sdcard",
            "sim/../sdcard", "../sim/../sdcard", nullptr
        };
        _basePath[0] = '\0';
        for (int i = 0; tries[i]; i++) {
            if (stat(tries[i], &st) == 0) {
                snprintf(_basePath, sizeof(_basePath), "%s", tries[i]);
                break;
            }
        }
        ::printf("[SD-SIM] SD simulation active (base: %s)\n",
                 _basePath[0] ? _basePath : "NOT FOUND");
        return _basePath[0] != '\0';
    }

    SimFile open(const char* path, int mode = FILE_READ) {
        char localPath[512];
        // Map /cardputer-sos/* to sdcard/cardputer-sos/*
        const char* p = path;
        if (p[0] == '/') p++;
        snprintf(localPath, sizeof(localPath), "%s/%s", _basePath, p);

        if (mode == FILE_WRITE) {
            // Create parent dirs
            char dir[512];
            snprintf(dir, sizeof(dir), "%s", localPath);
            char* lastSlash = strrchr(dir, '/');
            if (lastSlash) {
                *lastSlash = '\0';
                char cmd[600];
                snprintf(cmd, sizeof(cmd), "mkdir -p '%s'", dir);
                system(cmd);
            }
            FILE* fp = fopen(localPath, "w");
            return SimFile(fp);
        } else {
            FILE* fp = fopen(localPath, "rb");
            if (!fp) {
                static int logCount = 0;
                if (logCount++ < 5)
                    ::printf("[SD-SIM] open FAILED: %s\n", localPath);
            }
            return SimFile(fp);
        }
    }

    bool exists(const char* path) {
        char localPath[512];
        const char* p = path;
        if (p[0] == '/') p++;
        snprintf(localPath, sizeof(localPath), "%s/%s", _basePath, p);
        struct stat st;
        return stat(localPath, &st) == 0;
    }

    bool mkdir(const char* path) {
        char localPath[512];
        const char* p = path;
        if (p[0] == '/') p++;
        snprintf(localPath, sizeof(localPath), "%s/%s", _basePath, p);
        char cmd[600];
        snprintf(cmd, sizeof(cmd), "mkdir -p '%s'", localPath);
        return system(cmd) == 0;
    }
};

inline SDClass& _getSD() { static SDClass inst; return inst; }
#define SD (_getSD())
