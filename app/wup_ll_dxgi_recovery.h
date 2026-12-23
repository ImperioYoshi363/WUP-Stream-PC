#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void *wup_ll_dxgi_open(int x, int y, int width, int height);
/* 1 = fresh DXGI update, 0 = timeout, -1 = fatal error, -2 = DXGI access lost. Pixels remain
   valid until the next grab or close. Times are per attempt, in ms. */
int wup_ll_dxgi_grab(void *p, const unsigned char **pixels,
                    double *wait_ms, double *active_ms);
void wup_ll_dxgi_close(void *p);
#ifdef __cplusplus
}
#endif
