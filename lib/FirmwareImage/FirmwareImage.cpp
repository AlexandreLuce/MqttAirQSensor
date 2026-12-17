#include "FirmwareImage.h"

#include <string.h>

namespace FirmwareImage
{
    // esp_image_header_t (24 bytes), then the first segment header (8 bytes),
    // then esp_app_desc_t whose first field is a magic word.
    static const uint8_t IMAGE_MAGIC = 0xE9;
    static const size_t CHIP_ID_OFFSET = 12;
    static const size_t APP_DESC_OFFSET = 0x20;
    static const uint32_t APP_DESC_MAGIC = 0xABCD5432;

    HeaderCheck checkHeader(const uint8_t *data, size_t len, uint16_t expectedChipId)
    {
        if (data == nullptr || len < HEADER_SIZE)
            return HeaderCheck::TooShort;
        if (data[0] != IMAGE_MAGIC)
            return HeaderCheck::NotEspImage;

        const uint16_t chipId = data[CHIP_ID_OFFSET] | (data[CHIP_ID_OFFSET + 1] << 8);
        if (chipId != expectedChipId)
            return HeaderCheck::WrongChip;

        const uint32_t magic = (uint32_t)data[APP_DESC_OFFSET] | ((uint32_t)data[APP_DESC_OFFSET + 1] << 8) |
                               ((uint32_t)data[APP_DESC_OFFSET + 2] << 16) |
                               ((uint32_t)data[APP_DESC_OFFSET + 3] << 24);
        if (magic != APP_DESC_MAGIC)
            return HeaderCheck::NotAnApp;

        return HeaderCheck::Ok;
    }

    const char *describe(HeaderCheck result)
    {
        switch (result)
        {
        case HeaderCheck::Ok:
            return "Firmware valide.";
        case HeaderCheck::TooShort:
            return "Fichier trop petit pour être un firmware.";
        case HeaderCheck::NotEspImage:
            return "Ce fichier n'est pas un firmware ESP32.";
        case HeaderCheck::WrongChip:
            return "Ce firmware est prévu pour une autre puce que l'ESP32-S3.";
        case HeaderCheck::NotAnApp:
            return "Ce fichier n'est pas une application : utilisez firmware.bin (pas factory.bin ni bootloader.bin).";
        }
        return "Firmware invalide.";
    }

    MarkerScanner::MarkerScanner(const char *marker) : _marker(marker), _len(strlen(marker))
    {
        if (_len >= MAX_MARKER)
            _len = MAX_MARKER - 1;
    }

    void MarkerScanner::reset()
    {
        _carryLen = 0;
        _found = false;
    }

    bool MarkerScanner::search(const uint8_t *data, size_t len) const
    {
        if (_len == 0)
            return true;
        if (len < _len)
            return false;
        for (size_t i = 0; i + _len <= len; i++)
        {
            if (data[i] == (uint8_t)_marker[0] && memcmp(data + i, _marker, _len) == 0)
                return true;
        }
        return false;
    }

    void MarkerScanner::feed(const uint8_t *data, size_t len)
    {
        if (_found || data == nullptr || len == 0)
            return;

        const size_t keep = _len > 0 ? _len - 1 : 0; // bytes that may start a split marker

        // Marker split between the end of the previous chunks and this one.
        uint8_t joined[2 * MAX_MARKER];
        const size_t head = len < keep ? len : keep;
        memcpy(joined, _carry, _carryLen);
        memcpy(joined + _carryLen, data, head);
        if (search(joined, _carryLen + head) || search(data, len))
        {
            _found = true;
            return;
        }

        // Keep the last `keep` bytes of (carry + data) for the next chunk.
        if (len >= keep)
        {
            memcpy(_carry, data + len - keep, keep);
            _carryLen = keep;
        }
        else
        {
            const size_t total = _carryLen + len; // < 2 * MAX_MARKER
            const size_t kept = total < keep ? total : keep;
            memcpy(joined, _carry, _carryLen);
            memcpy(joined + _carryLen, data, len);
            memcpy(_carry, joined + total - kept, kept);
            _carryLen = kept;
        }
    }
}
