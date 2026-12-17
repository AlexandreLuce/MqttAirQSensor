#include "ota.h"

#include <Update.h>
#include <esp_ota_ops.h>
#include <sdkconfig.h>
#include <FirmwareImage.h>

#include "app_state.h"

// Confirm a newly installed firmware after this time without crash.
static const unsigned long OTA_CONFIRM_MS = 30000;

// Present in every OTA-capable MqttAirQSensor firmware: an upload without it is
// refused, so that neither a firmware of another project nor an older version
// without OTA (which would require USB to update again) can be installed.
static const char FW_MARKER[] = "MqttAirQSensor:ota-v1";

// The Arduino core confirms a new firmware right at boot by default.
// Returning true here lets us confirm it ourselves, once it proved stable.
extern "C" bool verifyRollbackLater() { return true; }

static bool confirmChecked = false;
static bool pendingVerify = false;

static struct
{
    bool active = false;
    bool success = false;
    bool headerChecked = false;
    size_t received = 0;
    char error[112] = {0};
} up;

static FirmwareImage::MarkerScanner marker(FW_MARKER);

// --- rollback ---------------------------------------------------------------

static void readRunningState()
{
    esp_ota_img_states_t state;
    const esp_partition_t *running = esp_ota_get_running_partition();
    pendingVerify = running && esp_ota_get_state_partition(running, &state) == ESP_OK &&
                    state == ESP_OTA_IMG_PENDING_VERIFY;
}

void otaLoop()
{
    if (!confirmChecked)
    {
        confirmChecked = true;
        readRunningState();
        if (pendingVerify)
            LOGF("[OTA] New firmware, confirmation in %lus\n", OTA_CONFIRM_MS / 1000);
    }

    if (pendingVerify && millis() > OTA_CONFIRM_MS)
    {
        if (esp_ota_mark_app_valid_cancel_rollback() == ESP_OK)
            LOGF("[OTA] Firmware confirmed\n");
        pendingVerify = false;
    }
}

bool otaPendingVerify() { return pendingVerify; }

const char *otaRunningPartition()
{
    const esp_partition_t *running = esp_ota_get_running_partition();
    return running ? running->label : "?";
}

// --- upload -----------------------------------------------------------------

static bool fail(const char *message)
{
    if (up.error[0] == '\0')
        strlcpy(up.error, message, sizeof(up.error));
    if (Update.isRunning())
        Update.abort();
    up.active = false;
    up.success = false;
    LOGF("[OTA] Refused: %s\n", up.error);
    return false;
}

bool otaUploadStart()
{
    if (Update.isRunning())
        Update.abort();

    up.active = true;
    up.success = false;
    up.headerChecked = false;
    up.received = 0;
    up.error[0] = '\0';
    marker.reset();

    if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH))
        return fail(Update.errorString());

    LOGF("[OTA] Upload started\n");
    return true;
}

bool otaUploadWrite(const uint8_t *data, size_t len)
{
    if (!up.active)
        return false;

    if (!up.headerChecked)
    {
        // ESP32-S3 application image (not a factory image, bootloader or other file)
        const FirmwareImage::HeaderCheck check = FirmwareImage::checkHeader(data, len, CONFIG_IDF_FIRMWARE_CHIP_ID);
        if (check != FirmwareImage::HeaderCheck::Ok)
            return fail(FirmwareImage::describe(check));
        up.headerChecked = true;
    }

    marker.feed(data, len);

    if (Update.write(const_cast<uint8_t *>(data), len) != len)
        return fail(Update.errorString());

    up.received += len;
    return true;
}

bool otaUploadEnd()
{
    if (!up.active)
        return false;

    if (up.received == 0)
        return fail("Fichier vide.");
    if (!marker.found())
        return fail("Ce n'est pas un firmware MqttAirQSensor compatible OTA (version 2.1.0 ou plus).");

    // Update.end() verifies the image (checksum, SHA-256) and selects it for the next boot.
    if (!Update.end(true))
        return fail(Update.errorString());

    up.active = false;
    up.success = true;
    LOGF("[OTA] Success, %u bytes\n", (unsigned)up.received);
    return true;
}

void otaUploadAbort()
{
    if (up.active)
        fail("Envoi interrompu.");
}

bool otaUploadActive() { return up.active; }
bool otaUploadSucceeded() { return up.success; }
size_t otaUploadReceived() { return up.received; }
const char *otaUploadError() { return up.error[0] ? up.error : "Échec de la mise à jour."; }
