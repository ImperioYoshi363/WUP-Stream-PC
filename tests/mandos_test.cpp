/* mandos_test.cpp: app/mandos.cpp and wup_x360_bridge.cpp against a pretend ViGEm that keeps the last report: every
   button in the three layouts, the sticks, letting go, and that nothing stays plugged in. */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ViGEm/Client.h>
#include "mandos.h"
static XUSB_REPORT x; static DS4_REPORT_EX d; static int plugged, clients, fails; static char box[2][8];
static VIGEM_ERROR answer = VIGEM_ERROR_NONE;
extern "C" {
PVIGEM_CLIENT vigem_alloc(void) { clients++; return (PVIGEM_CLIENT)box[0]; }
void vigem_free(PVIGEM_CLIENT) { clients--; }
VIGEM_ERROR vigem_connect(PVIGEM_CLIENT) { return answer; }
void vigem_disconnect(PVIGEM_CLIENT) {}
PVIGEM_TARGET vigem_target_x360_alloc(void) { return (PVIGEM_TARGET)box[1]; }
PVIGEM_TARGET vigem_target_ds4_alloc(void) { return (PVIGEM_TARGET)box[1]; }
void vigem_target_free(PVIGEM_TARGET) {}
VIGEM_ERROR vigem_target_add(PVIGEM_CLIENT, PVIGEM_TARGET) { plugged++; return VIGEM_ERROR_NONE; }
VIGEM_ERROR vigem_target_remove(PVIGEM_CLIENT, PVIGEM_TARGET) { plugged--; return VIGEM_ERROR_NONE; }
VIGEM_ERROR vigem_target_x360_update(PVIGEM_CLIENT, PVIGEM_TARGET, XUSB_REPORT r) { x = r; return VIGEM_ERROR_NONE; }
VIGEM_ERROR vigem_target_ds4_update_ex(PVIGEM_CLIENT, PVIGEM_TARGET, DS4_REPORT_EX r) { d = r; return VIGEM_ERROR_NONE; }
}
static void check(int ok, const char *what, unsigned got, unsigned want) { if (!ok) { fails++; printf("MAL %s: %X, esperaba %X\n", what, got, want); } }
typedef struct { const char *n; unsigned pad, nin, xb, ps, sp; int lt; } row;
int main() {
    static const row t[] = {
        { "A", WUPSTREAM_A, XUSB_GAMEPAD_A, XUSB_GAMEPAD_B, DS4_BUTTON_CIRCLE },   { "B", WUPSTREAM_B, XUSB_GAMEPAD_B, XUSB_GAMEPAD_A, DS4_BUTTON_CROSS },
        { "X", WUPSTREAM_X, XUSB_GAMEPAD_X, XUSB_GAMEPAD_Y, DS4_BUTTON_TRIANGLE }, { "Y", WUPSTREAM_Y, XUSB_GAMEPAD_Y, XUSB_GAMEPAD_X, DS4_BUTTON_SQUARE },
        { "L", WUPSTREAM_L, XUSB_GAMEPAD_LEFT_SHOULDER, XUSB_GAMEPAD_LEFT_SHOULDER, DS4_BUTTON_SHOULDER_LEFT },
        { "R", WUPSTREAM_R, XUSB_GAMEPAD_RIGHT_SHOULDER, XUSB_GAMEPAD_RIGHT_SHOULDER, DS4_BUTTON_SHOULDER_RIGHT },
        { "ZL", WUPSTREAM_ZL, 0, 0, DS4_BUTTON_TRIGGER_LEFT, 0, 1 }, { "ZR", WUPSTREAM_ZR, 0, 0, DS4_BUTTON_TRIGGER_RIGHT, 0, 2 },
        { "+", WUPSTREAM_PLUS, XUSB_GAMEPAD_START, XUSB_GAMEPAD_START, DS4_BUTTON_OPTIONS }, { "-", WUPSTREAM_MINUS, XUSB_GAMEPAD_BACK, XUSB_GAMEPAD_BACK, DS4_BUTTON_SHARE },
        { "L3", WUPSTREAM_L3, XUSB_GAMEPAD_LEFT_THUMB, XUSB_GAMEPAD_LEFT_THUMB, DS4_BUTTON_THUMB_LEFT }, { "R3", WUPSTREAM_R3, XUSB_GAMEPAD_RIGHT_THUMB, XUSB_GAMEPAD_RIGHT_THUMB, DS4_BUTTON_THUMB_RIGHT },
        { "HOME", WUPSTREAM_HOME, 0, 0, 0, DS4_SPECIAL_BUTTON_PS }, { "TV", WUPSTREAM_TV, 0, 0, 0, DS4_SPECIAL_BUTTON_TOUCHPAD },
        { "arriba", WUPSTREAM_UP, XUSB_GAMEPAD_DPAD_UP, XUSB_GAMEPAD_DPAD_UP, ~0u }, { "abajo", WUPSTREAM_DOWN, XUSB_GAMEPAD_DPAD_DOWN, XUSB_GAMEPAD_DPAD_DOWN, ~0u },
        { "izquierda", WUPSTREAM_LEFT, XUSB_GAMEPAD_DPAD_LEFT, XUSB_GAMEPAD_DPAD_LEFT, ~0u }, { "derecha", WUPSTREAM_RIGHT, XUSB_GAMEPAD_DPAD_RIGHT, XUSB_GAMEPAD_DPAD_RIGHT, ~0u } };
    static const unsigned hat[] = { DS4_BUTTON_DPAD_NORTH, DS4_BUTTON_DPAD_SOUTH, DS4_BUTTON_DPAD_WEST, DS4_BUTTON_DPAD_EAST };
    int checks = 0;
    for (int m = 0; m < 3; m++) {
        if (!mandos_abrir(m == 2 ? MANDO_PS4 : MANDO_XBOX, m == 1)) { puts("no abre"); return 1; }
        for (unsigned i = 0; i < sizeof t / sizeof *t; i++) {
            wupstream_input_t in = {}; in.accel[2] = -8192; in.buttons = t[i].pad;
            mandos_actualizar(&in); checks++;
            const auto &r = d.Report;
            if (m < 2) { check(x.wButtons == (m ? t[i].xb : t[i].nin), t[i].n, x.wButtons, m ? t[i].xb : t[i].nin);
                         check((x.bLeftTrigger == 255) == (t[i].lt == 1) && (x.bRightTrigger == 255) == (t[i].lt == 2), t[i].n, x.bLeftTrigger, x.bRightTrigger); }
            else { unsigned want = t[i].ps == ~0u ? hat[i - 14] : t[i].ps | DS4_BUTTON_DPAD_NONE;
                   check(r.wButtons == want && r.bSpecial == t[i].sp, t[i].n, r.wButtons, want); }
        }
        wupstream_input_t in = {}; in.lx = 1200; in.ly = 1200; in.rx = -1200; in.ry = -1200; in.buttons = WUPSTREAM_A | WUPSTREAM_ZR;
        mandos_actualizar(&in);
        if (m < 2) check(x.sThumbLX == 32767 && x.sThumbLY == 32767 && x.sThumbRX == -32768 && x.sThumbRY == -32768, "palancas", 0, 0);
        else check(d.Report.bThumbLX == 255 && d.Report.bThumbLY == 0 && d.Report.bThumbRX == 0 && d.Report.bThumbRY == 255, "palancas", d.Report.bThumbLY, 0);
        mandos_soltar();
        if (m < 2) check(!x.wButtons && !x.bRightTrigger && !x.sThumbLX, "soltar", x.wButtons, 0);
        else check(d.Report.wButtons == DS4_BUTTON_DPAD_NONE && !d.Report.bTriggerR && d.Report.bThumbLX == 128, "soltar", d.Report.wButtons, DS4_BUTTON_DPAD_NONE);
        checks += 2;
        mandos_cerrar();
    }
    check(!plugged && !clients, "queda conectado", plugged, clients);
    answer = VIGEM_ERROR_BUS_NOT_FOUND;
    check(mandos_estado() == VIGEM_FALTA && !mandos_abrir(MANDO_XBOX, 0) && !mandos_abrir(MANDO_PS4, 0) && !clients, "sin ViGEmBus", clients, 0);
    answer = VIGEM_ERROR_BUS_VERSION_MISMATCH; check(mandos_estado() == VIGEM_NO_RESPONDE, "version", 0, 0);
    answer = VIGEM_ERROR_NONE; check(mandos_estado() == VIGEM_BIEN && !clients, "presente", 0, 0);
    printf("%s: %d comprobaciones, %d fallos\n", fails ? "HAY FALLOS" : "TODO BIEN", checks + 4, fails);
    return fails != 0;
}
