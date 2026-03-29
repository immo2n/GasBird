#pragma once
#include <Arduino.h>
#include <functional>

using OtaStatusCallback = std::function<void(const char *msg)>;

class OtaManager {
public:
    static void begin(const char *manifestUrl, const char *currentVersion);
    static void setStatusCallback(OtaStatusCallback cb);
    static void checkAndUpdateAsync();
    static bool isUpdating();
    static int getProgress();
    static const char *getStatus();

private:
    static void otaTask(void *param);
    static bool checkAndUpdateInternal();
    static bool downloadAndFlash(const String &url, int firmwareSize);
    static bool isNewerVersion(const String &remote, const String &current);

    static void notify(const char *msg);
    static String manifestUrl;
    static String currentVersion;
    static OtaStatusCallback statusCallback;
    static volatile bool updating;
    static volatile int progress;
    static char statusBuf[32];
};
