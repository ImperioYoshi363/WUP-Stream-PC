#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <ViGEm/Client.h>
#include "wup_x360_bridge.h"

static PVIGEM_CLIENT client = nullptr;
static PVIGEM_TARGET target = nullptr;
static bool connected = false;
static bool attached = false;

/* Zona muerta y escala del stick a Xbox 360. */
static SHORT convert_axis(int value) {
    const int deadzone = 160;
    const int maximum = 1200;

    if (value > maximum) value = maximum;
    if (value < -maximum) value = -maximum;

    if (value > -deadzone && value < deadzone)
        return 0;

    if (value >= deadzone) {
        return (SHORT)(
            (int64_t)(value - deadzone) * 32767 /
            (maximum - deadzone)
        );
    }

    return (SHORT)(
        (int64_t)(value + deadzone) * 32768 /
        (maximum - deadzone)
    );
}

extern "C" void wup_x360_close(void) {
    if (target) {
        if (attached)
            vigem_target_remove(client, target);

        vigem_target_free(target);
        target = nullptr;
    }

    if (client) {
        if (connected)
            vigem_disconnect(client);

        vigem_free(client);
        client = nullptr;
    }

    connected = false;
    attached = false;
}

extern "C" int wup_x360_open(void) {
    client = vigem_alloc();

    if (!client) {
        fprintf(stderr, "[X360-ERROR] vigem_alloc\n");
        return 0;
    }

    VIGEM_ERROR err = vigem_connect(client);

    if (!VIGEM_SUCCESS(err)) {
        fprintf(stderr,
            "[X360-ERROR] vigem_connect=0x%08X\n",
            (unsigned)err);
        wup_x360_close();
        return 0;
    }

    connected = true;
    target = vigem_target_x360_alloc();

    if (!target) {
        fprintf(stderr, "[X360-ERROR] Crear mando\n");
        wup_x360_close();
        return 0;
    }

    err = vigem_target_add(client, target);

    if (!VIGEM_SUCCESS(err)) {
        fprintf(stderr,
            "[X360-ERROR] vigem_target_add=0x%08X\n",
            (unsigned)err);
        wup_x360_close();
        return 0;
    }

    attached = true;

    fprintf(stderr,
        "[X360] Mando Xbox 360 virtual conectado\n");

    return 1;
}

extern "C" int wup_x360_update(
    const wupstream_input_t *in
) {
    if (!attached || !in)
        return 0;

    XUSB_REPORT report = {};

    uint32_t b = in->buttons;

    if (b & WUPSTREAM_A) report.wButtons |= XUSB_GAMEPAD_A;
    if (b & WUPSTREAM_B) report.wButtons |= XUSB_GAMEPAD_B;
    if (b & WUPSTREAM_X) report.wButtons |= XUSB_GAMEPAD_X;
    if (b & WUPSTREAM_Y) report.wButtons |= XUSB_GAMEPAD_Y;

    if (b & WUPSTREAM_UP)
        report.wButtons |= XUSB_GAMEPAD_DPAD_UP;
    if (b & WUPSTREAM_DOWN)
        report.wButtons |= XUSB_GAMEPAD_DPAD_DOWN;
    if (b & WUPSTREAM_LEFT)
        report.wButtons |= XUSB_GAMEPAD_DPAD_LEFT;
    if (b & WUPSTREAM_RIGHT)
        report.wButtons |= XUSB_GAMEPAD_DPAD_RIGHT;

    if (b & WUPSTREAM_L)
        report.wButtons |= XUSB_GAMEPAD_LEFT_SHOULDER;
    if (b & WUPSTREAM_R)
        report.wButtons |= XUSB_GAMEPAD_RIGHT_SHOULDER;

    if (b & WUPSTREAM_PLUS)
        report.wButtons |= XUSB_GAMEPAD_START;
    if (b & WUPSTREAM_MINUS)
        report.wButtons |= XUSB_GAMEPAD_BACK;

    if (b & WUPSTREAM_L3)
        report.wButtons |= XUSB_GAMEPAD_LEFT_THUMB;
    if (b & WUPSTREAM_R3)
        report.wButtons |= XUSB_GAMEPAD_RIGHT_THUMB;

    report.bLeftTrigger =
        (b & WUPSTREAM_ZL) ? 255 : 0;
    report.bRightTrigger =
        (b & WUPSTREAM_ZR) ? 255 : 0;

    report.sThumbLX = convert_axis(in->lx);
    report.sThumbLY = convert_axis(in->ly);
    report.sThumbRX = convert_axis(in->rx);
    report.sThumbRY = convert_axis(in->ry);

    VIGEM_ERROR err = vigem_target_x360_update(
        client, target, report
    );

    if (!VIGEM_SUCCESS(err)) {
        fprintf(stderr,
            "[X360-ERROR] Update=0x%08X\n",
            (unsigned)err);
        return 0;
    }

    return 1;
}
