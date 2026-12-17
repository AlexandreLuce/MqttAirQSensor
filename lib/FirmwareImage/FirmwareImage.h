#pragma once

#include <stddef.h>
#include <stdint.h>

// Checks of a firmware file received for an OTA update (pure functions, no
// hardware access). Covered by the unit tests in test/test_firmware_image.

namespace FirmwareImage
{
    enum class HeaderCheck
    {
        Ok,
        TooShort,    // not enough bytes to read the headers
        NotEspImage, // first byte is not the ESP image magic 0xE9
        WrongChip,   // built for another chip (e.g. ESP32 instead of ESP32-S3)
        NotAnApp     // no application descriptor: bootloader, factory image, partition table...
    };

    // Minimum number of bytes checkHeader() needs.
    static const size_t HEADER_SIZE = 0x30;

    // Checks the ESP image header and the application descriptor found at the
    // start of an application binary (firmware.bin).
    HeaderCheck checkHeader(const uint8_t *data, size_t len, uint16_t expectedChipId);

    // Message (French) explaining a check result to the user.
    const char *describe(HeaderCheck result);

    // Looks for a text marker in data received in chunks, including when the
    // marker is split across two chunks.
    class MarkerScanner
    {
    public:
        static const size_t MAX_MARKER = 32;

        explicit MarkerScanner(const char *marker);
        void reset();
        void feed(const uint8_t *data, size_t len);
        bool found() const { return _found; }

    private:
        bool search(const uint8_t *data, size_t len) const;

        const char *_marker;
        size_t _len;
        uint8_t _carry[MAX_MARKER];
        size_t _carryLen = 0;
        bool _found = false;
    };
}
