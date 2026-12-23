/* mandos.cpp (2026-12-22): the GamePad as a virtual Xbox 360 controller or DualShock 4, for WUP Stream PC.
   Xbox: host/examples/wup_x360_bridge.cpp, as it is. The two button layouts are wup_controller_bridge.cpp's:
     Nintendo  the letter counts: the GamePad's A is A, B is B...
     Xbox      the place counts: the GamePad's bottom button (B) is A, the right one (A) is B, X and Y likewise.
   PS4: buttons as wup_ds4_bridge.cpp, plus motion: the gyroscope's axes, scale and rest value of wup_splatoon_ds4.cpp
     (measured with SDL3 and on the pad, 2026-12-22), without its corrections for Splatoon: a real controller has none. */
#include <windows.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <ViGEm/Client.h>
#include "mandos.h"
#include "wup_x360_bridge.h"
#include "wup_splatoon_motion.h"

#define DS4_PER_DPS 16.43                      /* what SDL3 reads back as 1 degree/s */

static int tipo_abierto = -1;
static bool por_posicion = false;
static PVIGEM_CLIENT client = nullptr;
static PVIGEM_TARGET target = nullptr;
static splat_motion motion;

static double seconds(void) {
    static LARGE_INTEGER hz, origin;
    LARGE_INTEGER t;
    if (!hz.QuadPart) { QueryPerformanceFrequency(&hz); QueryPerformanceCounter(&origin); }
    QueryPerformanceCounter(&t);
    return (double)(t.QuadPart - origin.QuadPart) / (double)hz.QuadPart;
}

extern "C" int mandos_estado(void) {
    PVIGEM_CLIENT c = vigem_alloc();
    if (!c) return VIGEM_NO_RESPONDE;
    VIGEM_ERROR e = vigem_connect(c);
    if (VIGEM_SUCCESS(e)) vigem_disconnect(c);
    else fprintf(stderr, "[MANDO-ERROR] ViGEmBus: 0x%08X\n", (unsigned)e);
    vigem_free(c);
    return VIGEM_SUCCESS(e) ? VIGEM_BIEN : e == VIGEM_ERROR_BUS_NOT_FOUND ? VIGEM_FALTA : VIGEM_NO_RESPONDE;
}

static void ds4_close(void) {
    if (target) { vigem_target_remove(client, target); vigem_target_free(target); target = nullptr; }
    if (client) { vigem_disconnect(client); vigem_free(client); client = nullptr; }
}

static int ds4_open(void) {
    if (!(client = vigem_alloc())) return 0;
    VIGEM_ERROR e = vigem_connect(client);
    if (!VIGEM_SUCCESS(e)) {
        fprintf(stderr, "[MANDO-ERROR] connect: 0x%08X\n", (unsigned)e);
        vigem_free(client); client = nullptr;
        return 0;
    }
    PVIGEM_TARGET t = vigem_target_ds4_alloc();
    e = t ? vigem_target_add(client, t) : VIGEM_ERROR_BUS_NOT_FOUND;
    if (!VIGEM_SUCCESS(e)) {
        fprintf(stderr, "[MANDO-ERROR] add: 0x%08X\n", (unsigned)e);
        if (t) vigem_target_free(t);
        ds4_close();
        return 0;
    }
    target = t;
    splat_motion_init(&motion);
    motion.world = motion.level = 0;
    return 1;
}

static SHORT clip16(double v) { return (SHORT)(v > 32767 ? 32767 : v < -32768 ? -32768 : lround(v)); }

static BYTE axis(int value, bool invert) {
    const int dz = 160, maxval = 1200;
    if (value > maxval) value = maxval;
    if (value < -maxval) value = -maxval;
    if (invert) value = -value;
    if (value >= dz) return (BYTE)(128 + (value - dz) * 127 / (maxval - dz));
    if (value <= -dz) return (BYTE)(128 - (-value - dz) * 128 / (maxval - dz));
    return 128;
}

static DS4_DPAD_DIRECTIONS dpad(uint32_t b) {
    const bool u = b & WUPSTREAM_UP, d = b & WUPSTREAM_DOWN, l = b & WUPSTREAM_LEFT, r = b & WUPSTREAM_RIGHT;
    if (u && r) return DS4_BUTTON_DPAD_NORTHEAST;
    if (u && l) return DS4_BUTTON_DPAD_NORTHWEST;
    if (d && r) return DS4_BUTTON_DPAD_SOUTHEAST;
    if (d && l) return DS4_BUTTON_DPAD_SOUTHWEST;
    if (u) return DS4_BUTTON_DPAD_NORTH;
    if (d) return DS4_BUTTON_DPAD_SOUTH;
    if (l) return DS4_BUTTON_DPAD_WEST;
    if (r) return DS4_BUTTON_DPAD_EAST;
    return DS4_BUTTON_DPAD_NONE;
}

static int ds4_update(const wupstream_input_t *in) {
    static const struct { uint32_t pad; USHORT ds4; } map[] = {
        { WUPSTREAM_A, DS4_BUTTON_CIRCLE },         { WUPSTREAM_B, DS4_BUTTON_CROSS },
        { WUPSTREAM_X, DS4_BUTTON_TRIANGLE },       { WUPSTREAM_Y, DS4_BUTTON_SQUARE },
        { WUPSTREAM_L, DS4_BUTTON_SHOULDER_LEFT },  { WUPSTREAM_R, DS4_BUTTON_SHOULDER_RIGHT },
        { WUPSTREAM_ZL, DS4_BUTTON_TRIGGER_LEFT },  { WUPSTREAM_ZR, DS4_BUTTON_TRIGGER_RIGHT },
        { WUPSTREAM_PLUS, DS4_BUTTON_OPTIONS },     { WUPSTREAM_MINUS, DS4_BUTTON_SHARE },
        { WUPSTREAM_L3, DS4_BUTTON_THUMB_LEFT },    { WUPSTREAM_R3, DS4_BUTTON_THUMB_RIGHT },
    };
    const uint32_t b = in->buttons;
    DS4_REPORT_EX report = {};
    auto &r = report.Report;
    r.bThumbLX = axis(in->lx, false);
    r.bThumbLY = axis(in->ly, true);
    r.bThumbRX = axis(in->rx, false);
    r.bThumbRY = axis(in->ry, true);
    r.wButtons = (USHORT)dpad(b);
    for (auto &m : map) if (b & m.pad) r.wButtons |= m.ds4;
    if (b & WUPSTREAM_HOME) r.bSpecial |= DS4_SPECIAL_BUTTON_PS;
    if (b & WUPSTREAM_TV) r.bSpecial |= DS4_SPECIAL_BUTTON_TOUCHPAD;
    r.bTriggerL = (b & WUPSTREAM_ZL) ? 255 : 0;
    r.bTriggerR = (b & WUPSTREAM_ZR) ? 255 : 0;
    r.sCurrentTouch.bIsUpTrackingNum1 = 0x80;
    r.sCurrentTouch.bIsUpTrackingNum2 = 0x80;

    const double t = seconds();
    const int rested = motion.rested;
    double turn[3];                                             /* pitch, turn, roll in degrees/s */
    splat_motion_step(&motion, t, in->accel, in->gyro, turn);
    if (motion.rested && !rested) fprintf(stderr, "[MANDO] Giroscopio calibrado (variacion %.2f grados/s)\n", motion.spread);
    r.wGyroX = clip16(turn[0] * DS4_PER_DPS);
    r.wGyroY = clip16(turn[1] * DS4_PER_DPS);
    r.wGyroZ = clip16(turn[2] * DS4_PER_DPS);
    r.wAccelX = clip16(-(double)in->accel[1]);
    r.wAccelY = clip16(-(double)in->accel[2]);
    r.wAccelZ = clip16((double)in->accel[0]);
    r.wTimestamp = (USHORT)(uint64_t)(t * 187500.0);

    const VIGEM_ERROR e = vigem_target_ds4_update_ex(client, target, report);
    if (!VIGEM_SUCCESS(e)) fprintf(stderr, "[MANDO-ERROR] update: 0x%08X\n", (unsigned)e);
    return VIGEM_SUCCESS(e);
}

extern "C" int mandos_abrir(int tipo, int botones_xbox) {
    mandos_cerrar();
    if (!(tipo == MANDO_PS4 ? ds4_open() : wup_x360_open())) return 0;
    tipo_abierto = tipo;
    por_posicion = botones_xbox != 0;
    fprintf(stderr, "[MANDO] %s\n", tipo == MANDO_PS4 ? "PS4 (DualShock 4) con giroscopio"
            : por_posicion ? "Xbox 360, botones como en Xbox" : "Xbox 360, botones como en Nintendo");
    return 1;
}

extern "C" int mandos_actualizar(const wupstream_input_t *in) {
    if (tipo_abierto == MANDO_PS4) return ds4_update(in);
    if (tipo_abierto != MANDO_XBOX) return 0;
    if (!por_posicion) return wup_x360_update(in);
    wupstream_input_t m = *in;
    const uint32_t b = in->buttons;
    m.buttons &= ~(uint32_t)(WUPSTREAM_A | WUPSTREAM_B | WUPSTREAM_X | WUPSTREAM_Y);
    if (b & WUPSTREAM_A) m.buttons |= WUPSTREAM_B;
    if (b & WUPSTREAM_B) m.buttons |= WUPSTREAM_A;
    if (b & WUPSTREAM_X) m.buttons |= WUPSTREAM_Y;
    if (b & WUPSTREAM_Y) m.buttons |= WUPSTREAM_X;
    return wup_x360_update(&m);
}

extern "C" int mandos_soltar(void) {
    if (tipo_abierto == MANDO_XBOX) {
        const wupstream_input_t nada = {};
        return wup_x360_update(&nada);
    }
    if (tipo_abierto != MANDO_PS4) return 0;
    DS4_REPORT_EX report = {};                                  /* (not through the motion code: 0 is not a reading) */
    auto &r = report.Report;
    r.bThumbLX = r.bThumbLY = r.bThumbRX = r.bThumbRY = 128;
    r.wButtons = DS4_BUTTON_DPAD_NONE;
    r.sCurrentTouch.bIsUpTrackingNum1 = r.sCurrentTouch.bIsUpTrackingNum2 = 0x80;
    r.wAccelY = 8192;
    r.wTimestamp = (USHORT)(uint64_t)(seconds() * 187500.0);
    return VIGEM_SUCCESS(vigem_target_ds4_update_ex(client, target, report));
}

extern "C" void mandos_cerrar(void) {
    if (tipo_abierto >= 0) mandos_soltar();
    if (tipo_abierto == MANDO_XBOX) wup_x360_close();
    if (tipo_abierto == MANDO_PS4) ds4_close();
    tipo_abierto = -1;
}
