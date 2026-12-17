#pragma once

#include <Arduino.h>

// Firmware update over the air (upload from the web interface), with
// validation of the uploaded image and automatic rollback: a new firmware is
// only confirmed after OTA_CONFIRM_MS of normal operation. If it crashes
// before that, the bootloader restarts the previous firmware.

void otaLoop();                  // confirms the running firmware once it proved stable
bool otaPendingVerify();         // true while the running firmware is not confirmed yet
const char *otaRunningPartition();

// Upload, fed chunk by chunk by the web server.
bool otaUploadStart();
bool otaUploadWrite(const uint8_t *data, size_t len);
bool otaUploadEnd();
void otaUploadAbort();
bool otaUploadActive();
bool otaUploadSucceeded();
size_t otaUploadReceived();
const char *otaUploadError();
