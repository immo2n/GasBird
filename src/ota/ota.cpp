#include "ota.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <mbedtls/aes.h>

#include "config.h"

String OtaManager::manifestUrl = "";
String OtaManager::currentVersion = "";
OtaStatusCallback OtaManager::statusCallback = nullptr;
volatile bool OtaManager::updating = false;
volatile int OtaManager::progress = 0;
char OtaManager::statusBuf[32] = "";

bool OtaManager::isUpdating() { return updating; }
int OtaManager::getProgress() { return progress; }
const char *OtaManager::getStatus() { return statusBuf; }

void OtaManager::notify(const char *msg) {
    Serial.println(msg);
    strncpy(statusBuf, msg, sizeof(statusBuf) - 1);
    statusBuf[sizeof(statusBuf) - 1] = '\0';
    if (statusCallback)
        statusCallback(msg);
}

void OtaManager::begin(const char *url, const char *version) {
    manifestUrl = String(url);
    currentVersion = String(version);
}

void OtaManager::setStatusCallback(OtaStatusCallback cb) {
    statusCallback = cb;
}

void OtaManager::checkAndUpdateAsync() {
    if (WiFi.status() != WL_CONNECTED || updating)
        return;
    xTaskCreate(otaTask, "ota_task", 16384, nullptr, 1, nullptr);
}

void OtaManager::otaTask(void *param) {
    checkAndUpdateInternal();
    vTaskDelete(nullptr);
}

bool OtaManager::isNewerVersion(const String &remote, const String &current) {
    int rMaj = 0, rMin = 0, rPat = 0;
    int cMaj = 0, cMin = 0, cPat = 0;
    sscanf(remote.c_str(), "%d.%d.%d", &rMaj, &rMin, &rPat);
    sscanf(current.c_str(), "%d.%d.%d", &cMaj, &cMin, &cPat);

    if (rMaj != cMaj) return rMaj > cMaj;
    if (rMin != cMin) return rMin > cMin;
    return rPat > cPat;
}

bool OtaManager::checkAndUpdateInternal() {
    notify("OTA: Checking...");

    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.setTimeout(10000);
    if (!http.begin(client, manifestUrl)) {
        notify("OTA: Manifest failed");
        http.end();
        return false;
    }

    int code = http.GET();
    if (code != 200) {
        Serial.printf("OTA: Manifest HTTP %d\n", code);
        notify("OTA: Manifest error");
        http.end();
        return false;
    }

    String body = http.getString();
    http.end();

    JsonDocument doc;
    if (deserializeJson(doc, body) != DeserializationError::Ok) {
        notify("OTA: Bad manifest JSON");
        return false;
    }

    String remoteVersion = doc["version"].as<String>();
    String binUrl = doc["url"].as<String>();
    int firmwareSize = doc["size"] | 0;

    if (!isNewerVersion(remoteVersion, currentVersion)) {
        notify("OTA: Up to date");
        return false;
    }

    if (firmwareSize <= 0) {
        notify("OTA: Missing size");
        return false;
    }

    Serial.printf("OTA: Update available %s -> %s (%d bytes)\n",
                  currentVersion.c_str(), remoteVersion.c_str(), firmwareSize);

    updating = true;
    progress = 0;
    notify("Downloading...");

    return downloadAndFlash(binUrl, firmwareSize);
}

bool OtaManager::downloadAndFlash(const String &url, int firmwareSize) {
    WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;
    http.setTimeout(60000);
    if (!http.begin(client, url)) {
        notify("OTA: HTTP begin failed");
        updating = false;
        return false;
    }

    int code = http.GET();
    if (code != 200) {
        Serial.printf("OTA: Download HTTP %d\n", code);
        notify("OTA: Download failed");
        http.end();
        updating = false;
        return false;
    }

    int totalEncrypted = http.getSize();
    if (totalEncrypted <= 16) {
        notify("OTA: File too small");
        http.end();
        updating = false;
        return false;
    }

    WiFiClient *stream = http.getStreamPtr();

    // Read 16-byte IV from the start of the stream
    uint8_t iv[16];
    int ivRead = 0;
    unsigned long ivDeadline = millis() + 5000;
    while (ivRead < 16 && millis() < ivDeadline) {
        if (stream->available())
            iv[ivRead++] = stream->read();
    }
    if (ivRead < 16) {
        notify("OTA: IV read failed");
        http.end();
        updating = false;
        return false;
    }

    mbedtls_aes_context aes;
    mbedtls_aes_init(&aes);
    const uint8_t key[32] = OTA_AES_KEY;
    if (mbedtls_aes_setkey_dec(&aes, key, 256) != 0) {
        notify("OTA: AES key error");
        mbedtls_aes_free(&aes);
        http.end();
        updating = false;
        return false;
    }

    // Update.begin with exact firmware size to reject padding bytes
    if (!Update.begin(firmwareSize)) {
        notify("OTA: No space");
        mbedtls_aes_free(&aes);
        http.end();
        updating = false;
        return false;
    }

    const int CHUNK = 4096;
    uint8_t encBuf[CHUNK];
    uint8_t decBuf[CHUNK];

    // remainingEnc: encrypted bytes left to read (after IV)
    // remainingPlain: actual firmware bytes left to write (strips PKCS7 padding)
    int remainingEnc = totalEncrypted - 16;
    int remainingPlain = firmwareSize;
    bool ok = true;

    notify("Flashing...");

    while (remainingEnc > 0 && ok) {
        int toRead = min(remainingEnc, CHUNK);
        int padded = (toRead + 15) & ~15;
        if (padded > CHUNK) padded = CHUNK;

        int got = 0;
        unsigned long deadline = millis() + 10000;
        while (got < padded && millis() < deadline) {
            int avail = stream->available();
            if (avail > 0)
                got += stream->readBytes(encBuf + got,
                                        (size_t)min(avail, padded - got));
        }

        if (got < padded) {
            notify("OTA: Stream timeout");
            ok = false;
            break;
        }

        // mbedtls_aes_crypt_cbc updates iv in-place for chaining
        if (mbedtls_aes_crypt_cbc(&aes, MBEDTLS_AES_DECRYPT, padded,
                                  iv, encBuf, decBuf) != 0) {
            notify("OTA: Decrypt error");
            ok = false;
            break;
        }

        // Cap write to remaining firmware bytes — strips PKCS7 padding
        int toWrite = min(toRead, remainingPlain);
        if (Update.write(decBuf, toWrite) != (size_t)toWrite) {
            notify("OTA: Flash write error");
            ok = false;
            break;
        }

        remainingEnc -= toRead;
        remainingPlain -= toWrite;
        progress = (100 * (firmwareSize - remainingPlain)) / firmwareSize;
    }

    mbedtls_aes_free(&aes);
    http.end();

    if (!ok) {
        Update.abort();
        updating = false;
        return false;
    }

    if (!Update.end(true)) {
        notify("OTA: Finalize failed");
        updating = false;
        return false;
    }

    progress = 100;
    notify("Verified!");
    delay(2000);

    ESP.restart();
    return true;
}
