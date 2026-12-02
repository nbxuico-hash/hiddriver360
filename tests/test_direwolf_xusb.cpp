#include "../hiddriver/direwolf_xusb.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void TestSynthetic20ByteReport() {
    const uint8_t sample[20] = {
        0x00, 0x14, // XUSB input report header
        0x01, 0x10, // D-pad UP + A button
        0xff, 0x7f, // triggers: 255, 127
        0x00, 0x80, // leftX: -32768
        0xff, 0x7f, // leftY: 32767
        0x00, 0x00, // rightX: 0
        0xff, 0xff, // rightY: -1
        0, 0, 0, 0, 0, 0
    };
    DirewolfXusbState state = {};
    assert(DirewolfParseXusbWiredInput(sample, sizeof(sample), &state));
    assert(state.buttons == 0x1001);
    assert(state.leftTrigger == 255 && state.rightTrigger == 127);
    assert(state.leftX == -32768 && state.leftY == 32767);
    assert(state.rightX == 0 && state.rightY == -1);

    uint8_t invalid[20];
    memcpy(invalid, sample, 20);
    assert(!DirewolfParseXusbWiredInput(invalid, 19, &state));
    invalid[0] = 0x01;
    assert(!DirewolfParseXusbWiredInput(invalid, 20, &state));
    invalid[0] = 0x00;
    invalid[1] = 0x13;
    assert(!DirewolfParseXusbWiredInput(invalid, 20, &state));
    assert(!DirewolfParseXusbWiredInput(NULL, 20, &state));
    assert(!DirewolfParseXusbWiredInput(sample, 20, NULL));
}

// Observed in a Flydigi Direwolf 1 USBPcap capture on 2026-12-02.
// The USB transfer is 32 bytes while the leading XUSB report has bSize 0x14.
// Bytes 14-19 aren't always zero; ignore them until characterized.
static void TestCaptured32ByteReports() {
    const uint8_t a_pressed[32] = {
        0x00,0x14,0x00,0x10,0x00,0x00,0x00,0xfe,
        0x00,0xfe,0x00,0x02,0x00,0xf7,0x00,0xfd,
        0x0f,0x10,0x00,0x00,0x00,0x7e,0x81,0x82,
        0x88,0x00,0x00,0x00,0x00,0x00,0x00,0x00
    };
    const uint8_t rt_fully_pressed[32] = {
        0x00,0x14,0x00,0x00,0x00,0xff,0x00,0x00,
        0x00,0x02,0x00,0x02,0x00,0xf7,0xf8,0xd2,
        0xff,0x00,0x20,0x00,0x00,0x80,0x7d,0x82,
        0x88,0x00,0xff,0x00,0x00,0x00,0x00,0x00
    };
    const uint8_t lt_fully_pressed[32] = {
        0x00,0x14,0x00,0x00,0xff,0x00,0x00,0x00,
        0x00,0x02,0x00,0x02,0x00,0xf7,0xfe,0xeb,
        0xff,0x00,0x10,0x00,0x00,0x80,0x7d,0x82,
        0x88,0xff,0x00,0x00,0x00,0x00,0x00,0x00
    };
    DirewolfXusbState state = {};
    assert(DirewolfParseXusbWiredInput(a_pressed, 32, &state));
    assert(state.buttons == 0x1000);
    assert(state.leftTrigger == 0 && state.rightTrigger == 0);
    assert(state.leftX == -512 && state.leftY == -512);
    assert(state.rightX == 512 && state.rightY == -2304);

    assert(DirewolfParseXusbWiredInput(rt_fully_pressed, 32, &state));
    assert(state.buttons == 0x0000);
    assert(state.leftTrigger == 0 && state.rightTrigger == 255);
    assert(DirewolfParseXusbWiredInput(lt_fully_pressed, 32, &state));
    assert(state.leftTrigger == 255 && state.rightTrigger == 0);
    assert(!DirewolfParseXusbWiredInput(lt_fully_pressed, 19, &state));
}

int main() {
    TestSynthetic20ByteReport();
    TestCaptured32ByteReports();
    puts("Direwolf XUSB decoder: synthetic + captured packets pass");
    return 0;
}
