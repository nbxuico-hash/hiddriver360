#pragma once
#include <stddef.h>
#include <stdint.h>

// Standard XUSB 1.0 wired-controller INPUT REPORT (report ID 0x00).
// This is a packet decoder ONLY: no USB enumeration, auth, or device init.
// The Flydigi Direwolf 1 has not yet been verified to emit this format.
struct DirewolfXusbState {
    uint16_t buttons;
    uint8_t leftTrigger;
    uint8_t rightTrigger;
    int16_t leftX;
    int16_t leftY;
    int16_t rightX;
    int16_t rightY;
};

static inline uint16_t DirewolfReadLE16(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline int16_t DirewolfReadSignedLE16(const uint8_t* p) {
    const uint16_t u = DirewolfReadLE16(p);
    // Avoid implementation-dependent unsigned -> signed narrowing.
    const int32_t val = (u < 0x8000u) ? (int32_t)u : ((int32_t)u - 65536);
    return (int16_t)val;
}

// Reports may be carried in a USB transfer larger than 20 bytes.
// Reject short packets, unrelated XUSB report IDs and invalid header size.
// Returns true only after the entire state has been populated.
static inline bool DirewolfParseXusbWiredInput(
    const uint8_t* data, size_t length, DirewolfXusbState* out) {
    if (!data || !out || length < 20)
        return false;
    if (data[0] != 0x00 || data[1] != 0x14)
        return false;

    DirewolfXusbState parsed = {};
    parsed.buttons = DirewolfReadLE16(data + 2);
    parsed.leftTrigger = data[4];
    parsed.rightTrigger = data[5];
    parsed.leftX = DirewolfReadSignedLE16(data + 6);
    parsed.leftY = DirewolfReadSignedLE16(data + 8);
    parsed.rightX = DirewolfReadSignedLE16(data + 10);
    parsed.rightY = DirewolfReadSignedLE16(data + 12);
    *out = parsed;
    return true;
}
