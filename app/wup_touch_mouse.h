#ifndef WUP_TOUCH_MOUSE_H
#define WUP_TOUCH_MOUSE_H

/* Wii U GamePad touch (854x480) -> Windows primary monitor mouse.
 * Integrate from the SAME thread that polls wupstream_input().
 * Does not modify UDP, audio, x264 or ViGEmBus.
 */
#include <windows.h>

static int wup_touch_mouse_down = 0;
static int wup_touch_mouse_missing = 0;

static void wup_touch_mouse_release(void) {
    if (!wup_touch_mouse_down) return;
    INPUT ev = {0};
    ev.type = INPUT_MOUSE;
    ev.mi.dwFlags = MOUSEEVENTF_LEFTUP;
    if (SendInput(1, &ev, sizeof ev) == 1)
        wup_touch_mouse_down = 0;
    wup_touch_mouse_missing = 0;
}

/* Call at each successful input poll. touched is 0/1,
 * tx=0..853 and ty=0..479 (already calibrated by libwupstream).
 */
static void wup_touch_mouse_update(int touched, int tx, int ty) {
    if (!touched) {
        /* Avoid false releases on one missing touch sample. */
        if (wup_touch_mouse_down && ++wup_touch_mouse_missing >= 2)
            wup_touch_mouse_release();
        return;
    }
    wup_touch_mouse_missing = 0;

    if (tx < 0) tx = 0;
    if (tx > 853) tx = 853;
    if (ty < 0) ty = 0;
    if (ty > 479) ty = 479;

    POINT primary_pt = {0, 0};
    HMONITOR monitor = MonitorFromPoint(primary_pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi = {0};
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(monitor, &mi)) return;

    int width = mi.rcMonitor.right - mi.rcMonitor.left;
    int height = mi.rcMonitor.bottom - mi.rcMonitor.top;
    if (width <= 0 || height <= 0) return;

    int x = mi.rcMonitor.left + (int)((long long)tx * (width - 1) / 853);
    int y = mi.rcMonitor.top + (int)((long long)ty * (height - 1) / 479);
    SetCursorPos(x, y);

    if (!wup_touch_mouse_down) {
        INPUT ev = {0};
        ev.type = INPUT_MOUSE;
        ev.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
        if (SendInput(1, &ev, sizeof ev) == 1)
            wup_touch_mouse_down = 1;
    }
}

#endif /* WUP_TOUCH_MOUSE_H */
