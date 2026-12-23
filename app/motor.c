/* motor.c (2026-12-22): the engine of WUP Stream PC. The window (App.cs) starts it and reads what it prints.
     wup_motor.exe IP pantalla|mando xbox|ps4 xbox|nintendo
     wup_motor.exe comprobar      only looks for ViGEmBus; its exit code: 0 there, 1 not installed, 2 it does not answer
   pantalla  the desktop, the PC's sound, the controller, and the touch screen as the mouse. The capture and the main loop
             are desktop_ll_dxgi_jit_default_xbox360_touch.c's (2026-12-04, the validated one).
   mando     only the controller. The GamePad shows the picture that comes first on stdin (854 x 480 BGRA); a touch hides
             it, the next one brings it back. No sound, no mouse. It is an ordinary stream: any WUP Stream pad app works.
   stdin     after the picture nothing more comes: when it closes (the window's Disconnect button, or the window is gone)
             the session ends.
   stderr    the log; lines "@..." are for the window: @conectando @conectado @imagen 0|1 @sonido 0|1 @fin REASON */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wupstream.h"
#include "wup_ll_dxgi_recovery.h"
#include "wup_audio_loopback.h"
#include "wup_touch_mouse.h"
#include "mandos.h"

#define FRAME_BYTES (WUPSTREAM_W * WUPSTREAM_H * 4)
#define STILL_MS 400                                   /* no new report for this long: let go of everything */

static HANDLE stop_event;
static volatile LONG opening = 1;
static LARGE_INTEGER hz;

static double ms_now(void) { LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart * 1000.0 / hz.QuadPart; }
static int stopping(void) { return WaitForSingleObject(stop_event, 0) == WAIT_OBJECT_0; }
static void say(const char *s) { fprintf(stderr, "@%s\n", s); fflush(stderr); }

static int read_all(HANDLE h, unsigned char *p, DWORD n) {
    while (n) {
        DWORD got = 0;
        if (!ReadFile(h, p, n, &got, NULL) || !got) return 0;
        p += got; n -= got;
    }
    return 1;
}

static DWORD WINAPI stdin_worker(LPVOID arg) {
    unsigned char b[64];
    (void)arg;
    while (read_all(GetStdHandle(STD_INPUT_HANDLE), b, 1)) { }
    SetEvent(stop_event);
    if (InterlockedCompareExchange(&opening, 0, 0)) {         /* (wupstream_open() cannot be interrupted, and nothing is open yet) */
        say("fin usuario");
        ExitProcess(0);
    }
    return 0;
}

/* ---- the desktop ---------------------------------------------------------------------------------------------- */
typedef struct {
    CRITICAL_SECTION lock;
    HANDLE ready, thread;
    unsigned char *latest;
    uint64_t sequence;
    int failed, x, y, w, h;
    double latest_at;
} Capture;

static int primary_display(Capture *c) {
    for (DWORD i = 0; i < 32; i++) {
        DISPLAY_DEVICEA dev = { .cb = sizeof dev };
        if (!EnumDisplayDevicesA(NULL, i, &dev, 0)) break;
        if (!(dev.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE) || !(dev.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP)) continue;
        DEVMODEA mode = { .dmSize = sizeof mode };
        if (!EnumDisplaySettingsA(dev.DeviceName, ENUM_CURRENT_SETTINGS, &mode)) break;
        c->x = mode.dmPosition.x; c->y = mode.dmPosition.y;
        c->w = (int)mode.dmPelsWidth; c->h = (int)mode.dmPelsHeight;
        fprintf(stderr, "[PANTALLA] %dx%d, %lu Hz\n", c->w, c->h, (unsigned long)mode.dmDisplayFrequency);
        return c->w > 0 && c->h > 0;
    }
    return 0;
}

/* Every update of the desktop. When Windows takes the capture away (a game goes full screen, the resolution changes, the
   lock screen) it is opened again, with the size the screen has by then, for up to 20 s. */
static DWORD WINAPI capture_worker(LPVOID arg) {
    Capture *c = arg;
    void *dx = wup_ll_dxgi_open(c->x, c->y, c->w, c->h);
    int failed = !dx;
    ULONGLONG lost_at = 0;
    while (!failed && !stopping()) {
        if (!dx) {
            if (GetTickCount64() - lost_at >= 20000) { failed = 1; break; }
            if (WaitForSingleObject(stop_event, 100) != WAIT_TIMEOUT) break;
            if (!primary_display(c) || !(dx = wup_ll_dxgi_open(c->x, c->y, c->w, c->h))) continue;
        }
        const unsigned char *px = NULL;
        double wait_ms, active_ms;
        int r = wup_ll_dxgi_grab(dx, &px, &wait_ms, &active_ms);
        if (r < 0) {
            if (!lost_at) { lost_at = GetTickCount64(); fprintf(stderr, "[PANTALLA] Captura perdida (%d); la abro otra vez\n", r); }
            wup_ll_dxgi_close(dx);
            dx = NULL;
        } else if (r > 0) {
            if (lost_at) { fprintf(stderr, "[PANTALLA] Recuperada en %llu ms\n", (unsigned long long)(GetTickCount64() - lost_at)); lost_at = 0; }
            EnterCriticalSection(&c->lock);
            memcpy(c->latest, px, FRAME_BYTES);
            c->latest_at = ms_now();
            c->sequence++;
            LeaveCriticalSection(&c->lock);
            SetEvent(c->ready);
        }
    }
    if (dx) wup_ll_dxgi_close(dx);
    if (failed) {
        EnterCriticalSection(&c->lock); c->failed = 1; LeaveCriticalSection(&c->lock);
        SetEvent(c->ready);
    }
    return 0;
}

/* ---- the sound: without it the session goes on; it is tried again every 2 s (the output was changed or unplugged) ---- */
static WupAudio audio;
static double audio_retry;
static int audio_on = -1;

static void audio_stop(void) {
    if (!audio.thread) return;
    SetEvent(audio.stop);
    WaitForSingleObject(audio.thread, INFINITE);
    CloseHandle(audio.thread);
    audio.thread = NULL;
}

static int audio_running(double t) {
    int on = audio.thread && InterlockedCompareExchange(&audio.started, 0, 0) && !InterlockedCompareExchange(&audio.failed, 0, 0);
    if (audio.thread && InterlockedCompareExchange(&audio.failed, 0, 0)) { audio_stop(); audio_retry = t + 2000; }
    if (!audio.thread && t >= audio_retry) {
        ResetEvent(audio.stop); ResetEvent(audio.ready);
        audio.failed = audio.started = 0;
        audio.wr = audio.rd = 0;
        audio.thread = CreateThread(NULL, 0, wa_worker, &audio, 0, NULL);
        audio_retry = t + 2000;
    }
    static double off_since;
    if (on) off_since = 0;
    else if (!off_since) off_since = t;
    if (on ? audio_on != 1 : audio_on != 0 && t - off_since > 1500) { audio_on = on; say(on ? "sonido 1" : "sonido 0"); }
    return on;
}

/* ---- the controls ---- */
typedef struct { int seq, neutral; double seq_at, touch_at; unsigned reports, lets_go, used, touches; } Controls;

static void controls_final(const Controls *k) {                /* for the log: which buttons came, not when */
    static const struct { unsigned b; const char *n; } t[] = {
        { WUPSTREAM_A, "A" }, { WUPSTREAM_B, "B" }, { WUPSTREAM_X, "X" }, { WUPSTREAM_Y, "Y" }, { WUPSTREAM_L, "L" }, { WUPSTREAM_R, "R" },
        { WUPSTREAM_ZL, "ZL" }, { WUPSTREAM_ZR, "ZR" }, { WUPSTREAM_L3, "L3" }, { WUPSTREAM_R3, "R3" }, { WUPSTREAM_PLUS, "+" },
        { WUPSTREAM_MINUS, "-" }, { WUPSTREAM_HOME, "HOME" }, { WUPSTREAM_TV, "TV" }, { WUPSTREAM_UP, "arriba" },
        { WUPSTREAM_DOWN, "abajo" }, { WUPSTREAM_LEFT, "izquierda" }, { WUPSTREAM_RIGHT, "derecha" } };
    char s[200] = "";
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++)
        if (k->used & t[i].b) { strcat(s, " "); strcat(s, t[i].n); }
    fprintf(stderr, "[FINAL] botones usados:%s | toques: %u\n", s[0] ? s : " ninguno", k->touches);
}

/* 0, or why the session is over. *in: what is pressed now (nothing while the GamePad's reports do not come). */
static const char *controls_read(wupstream *pad, Controls *k, wupstream_input_t *in) {
    if (wupstream_input(pad, in)) return "perdido";
    const double t = ms_now();
    const int seq = in->report[0] | in->report[1] << 8;
    k->used |= in->buttons;
    if (in->touched) {
        if (t - k->touch_at > 120) k->touches++;
        k->touch_at = t;
    }
    if (seq != k->seq) {
        k->seq = seq; k->seq_at = t; k->neutral = 0; k->reports++;
        return mandos_actualizar(in) ? NULL : "mando";
    }
    if (t - k->seq_at < STILL_MS) return NULL;
    memset(in, 0, sizeof *in);
    if (k->neutral) return NULL;
    k->neutral = 1; k->lets_go++;
    return mandos_soltar() ? NULL : "mando";
}

/* ---- controller only: the controls have their own thread, so they do not wait for the picture ---- */
typedef struct { wupstream *pad; Controls k; volatile LONG shown; const char *volatile why; } Only;

static DWORD WINAPI only_worker(LPVOID arg) {
    Only *o = arg;
    double touched_at = -1e9;
    wupstream_input_t in;
    while (!stopping() && !o->why) {
        const char *why = controls_read(o->pad, &o->k, &in);
        if (why) { o->why = why; break; }
        const double t = ms_now();
        if (in.touched) {
            if (t - touched_at > 120) {                        /* (a new touch: a sample missing in the middle is not one) */
                LONG now_shown = !o->shown;
                InterlockedExchange(&o->shown, now_shown);
                say(now_shown ? "imagen 1" : "imagen 0");
            }
            touched_at = t;
        }
        Sleep(2);
    }
    return 0;
}

static const char *run_only(wupstream *pad, const unsigned char *picture) {
    static unsigned char black[FRAME_BYTES];
    Only o = { .pad = pad, .shown = 1, .k = { .seq = -1, .touch_at = -1e9 } };
    HANDLE th = CreateThread(NULL, 0, only_worker, &o, 0, NULL);
    const char *why = th ? NULL : "memoria";
    const double t0 = ms_now();
    unsigned frames = 0;
    say("imagen 1");
    while (!why && !stopping()) {
        if (wupstream_frame(pad, o.shown ? picture : black, WUPSTREAM_W * 4, WUPSTREAM_BGRA)) why = "perdido";
        frames++;
        if (o.why) why = o.why;
    }
    if (why) o.why = why;
    if (th) { WaitForSingleObject(th, INFINITE); CloseHandle(th); }
    const double s = (ms_now() - t0) / 1000;
    fprintf(stderr, "[FINAL] %.1f s | %.2f imagenes/s | %.1f lecturas/s | soltado por falta de datos: %u\n", s, frames / s, o.k.reports / s, o.k.lets_go);
    controls_final(&o.k);
    return why;
}

/* ---- the desktop, the sound and the controller ---- */
static const char *run_desktop(wupstream *pad, Capture *c) {
    static unsigned char frame[FRAME_BYTES];
    static int16_t sound[2400 * 2];
    Controls k = { .seq = -1, .touch_at = -1e9 };
    uint64_t last_seq = 0;
    unsigned frames = 0, fresh = 0;
    double frame_at = 0, age_sum = 0;
    const char *why = NULL;
    LARGE_INTEGER start, sound_last, b;
    int64_t sound_rest = 0;
    QueryPerformanceCounter(&start);
    sound_last = start;
    while (!why && !stopping()) {
        wupstream_input_t in;                                  /* (the controls first, then the newest picture) */
        if ((why = controls_read(pad, &k, &in))) break;
        wup_touch_mouse_update(in.touched, in.tx, in.ty);
        EnterCriticalSection(&c->lock);
        const int failed = c->failed;
        if (!failed && c->sequence != last_seq) {
            memcpy(frame, c->latest, FRAME_BYTES);
            last_seq = c->sequence; frame_at = c->latest_at; fresh++;
        }
        LeaveCriticalSection(&c->lock);
        if (failed) { why = "pantalla"; break; }
        age_sum += ms_now() - frame_at;
        if (wupstream_frame(pad, frame, WUPSTREAM_W * 4, WUPSTREAM_BGRA)) { why = "perdido"; break; }
        frames++;

        QueryPerformanceCounter(&b);                           /* 48 kHz, by the time that went by */
        int64_t scaled = (b.QuadPart - sound_last.QuadPart) * 48000LL + sound_rest;
        sound_last = b;
        unsigned n = (unsigned)(scaled / hz.QuadPart);
        sound_rest = scaled % hz.QuadPart;
        if (n > 2400) n = 2400;
        if (audio_running(ms_now())) wa_take(&audio, sound, n);
        else memset(sound, 0, n * 4);
        if (n && wupstream_audio(pad, sound, (int)n)) why = "perdido";
        if (frames % 3600 == 0)
            fprintf(stderr, "[MARCHA] %u imagenes, %u nuevas, %.1f ms de antiguedad\n", frames, fresh, age_sum / frames);
    }
    wup_touch_mouse_release();
    QueryPerformanceCounter(&b);
    const double s = (double)(b.QuadPart - start.QuadPart) / hz.QuadPart;
    fprintf(stderr, "[FINAL] %.1f s | %.2f imagenes/s (%u nuevas) | antiguedad %.1f ms | %.1f lecturas/s | soltado por falta de datos: %u\n",
            s, frames / s, fresh, frames ? age_sum / frames : 0, k.reports / s, k.lets_go);
    controls_final(&k);
    return why;
}

int main(int argc, char **argv) {
    static unsigned char picture[FRAME_BYTES];
    SetProcessDPIAware();
    setvbuf(stderr, NULL, _IONBF, 0);
    QueryPerformanceFrequency(&hz);
    stop_event = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (argc == 2 && !strcmp(argv[1], "comprobar")) return mandos_estado();
    const int only = argc == 5 && !strcmp(argv[2], "mando"), ps4 = argc == 5 && !strcmp(argv[3], "ps4");
    if (argc != 5 || (!only && strcmp(argv[2], "pantalla")) || (!ps4 && strcmp(argv[3], "xbox")) ||
        (strcmp(argv[4], "xbox") && strcmp(argv[4], "nintendo"))) {
        fprintf(stderr, "uso: wup_motor IP pantalla|mando xbox|ps4 xbox|nintendo\n");
        say("fin uso");
        return 2;
    }
    if (only && !read_all(GetStdHandle(STD_INPUT_HANDLE), picture, FRAME_BYTES)) { say("fin usuario"); return 0; }
    HANDLE in_thread = CreateThread(NULL, 0, stdin_worker, NULL, 0, NULL);
    if (in_thread) CloseHandle(in_thread);

    const char *why = NULL;
    wupstream *pad = NULL;
    Capture c = { 0 };
    InitializeCriticalSection(&c.lock);
    InitializeCriticalSection(&audio.lock);
    c.latest = malloc(FRAME_BYTES);
    c.ready = CreateEventA(NULL, TRUE, FALSE, NULL);
    audio.stop = CreateEventA(NULL, TRUE, FALSE, NULL);
    audio.ready = CreateEventA(NULL, TRUE, FALSE, NULL);

    if (mandos_estado() != VIGEM_BIEN) { why = "vigem"; goto done; }
    if (!only) {
        if (!primary_display(&c) || !(c.thread = CreateThread(NULL, 0, capture_worker, &c, 0, NULL)) ||
            WaitForSingleObject(c.ready, 5000) != WAIT_OBJECT_0 || c.failed) { why = "pantalla"; goto done; }
    }
    say("conectando");
    pad = wupstream_open(argv[1], 12000);
    InterlockedExchange(&opening, 0);
    if (stopping()) goto done;
    if (!pad) { why = "noresponde"; goto done; }
    if (!mandos_abrir(ps4 ? MANDO_PS4 : MANDO_XBOX, !strcmp(argv[4], "xbox"))) { why = "vigem"; goto done; }
    SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);   /* (the pad does not count as activity) */
    say("conectado");
    why = only ? run_only(pad, picture) : run_desktop(pad, &c);

done:
    InterlockedExchange(&opening, 0);
    SetEvent(stop_event);
    mandos_cerrar();
    if (c.thread) { WaitForSingleObject(c.thread, 5000); }
    audio_stop();
    if (pad) wupstream_close(pad);
    char line[40];
    snprintf(line, sizeof line, "fin %s", why ? why : "usuario");
    say(line);
    return why != NULL;
}
