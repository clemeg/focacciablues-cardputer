#pragma once

#include "Arduino.h"
#include <cstdio>

// SD mock for simulator - writes GPX files to local filesystem
class SimFile {
    FILE* _fp = nullptr;
public:
    SimFile() {}
    SimFile(FILE* fp) : _fp(fp) {}
    operator bool() const { return _fp != nullptr; }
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

// Use SimFile instead of File for SD operations
#define File SimFile

class SDClass {
public:
    bool begin(int = -1) {
        ::printf("[SD-SIM] SD card simulation active (local filesystem)\n");
        return true; // Always available in simulator
    }
    SimFile open(const char* path, int mode = 0) {
        (void)mode;
        // Create directories if needed
        // Strip leading / for local path
        const char* localPath = path;
        if (localPath[0] == '/') localPath++;

        // Create parent directories
        char dir[256];
        snprintf(dir, sizeof(dir), "%s", localPath);
        char* lastSlash = strrchr(dir, '/');
        if (lastSlash) {
            *lastSlash = '\0';
            char cmd[300];
            snprintf(cmd, sizeof(cmd), "mkdir -p %s", dir);
            system(cmd);
        }

        FILE* fp = fopen(localPath, "w");
        if (fp) {
            ::printf("[SD-SIM] Opened file: %s\n", localPath);
        } else {
            ::printf("[SD-SIM] Failed to open: %s\n", localPath);
        }
        return SimFile(fp);
    }
};

static SDClass SD;
