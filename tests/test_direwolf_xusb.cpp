#include "../src/direwolf_xusb.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main() {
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
    puts("Direwolf XUSB decoder: all tests passed");
    return 0;
}
