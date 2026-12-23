/* wupstream_ll.c: libwupstream's low-latency engine, as WUP Stream PC uses it. A modified version (2026-11-26 to
   2026-12-22, ImperioYoshi363) of wupstream.c from ravensclawx's wup-stream 1.0.2, GPL-3.0-or-later. What changed is
   told below, newest first; the originals and their A/B tests are not in this repository.
   2026-12-22: the hello is protocol 3's (32 bytes, with the program's name): the Homebrew Menu's Stream answers no
   other, and the older WUP Stream app reads the same first four bytes.
   WUP Stream LL v0.6h = v0.6g + WUPSTREAM_LL_CUSHION=1 accepted (was 2..4; the default stays 2). Each frame waiting on
   the pad is 16.7 ms more on screen; the v0.6g video (2026-12-04) measured 88 ms from the monitor to the pad with
   cushion 2. With 1 the rules keep working as they are: a refresh is skipped when more than 1 waited through two
   refreshes, Smart Refill's short rule refills when the fewest waiting stayed at 0 through 3 windows and the latest
   report says 0; its reports rule (1..cushion-1 waiting in two reports) cannot fire at 1. A frame that comes later than
   the cushion allows now finds the decoder's queue empty more often: the pad's filler (LCD Filler app) puts an empty
   frame in (the picture repeats once) instead of a stall. [LL-CUSHION] says so at 1. Without the variable nothing changes.
   Also WUPSTREAM_LL_SKIP_WINDOWS=2..6: report windows in a row that must show more than the cushion waiting before a
   refresh is skipped (2 = as before, the default; 3 with LL_CUSHION=1). At cushion 1 the moment with one frame waiting
   lasts only from the decoder's take to our next frame; a window of reports can miss it, look like an extra frame and
   skip a refresh that was needed (loopback: repeated pictures). [LL-CONFIG] adds skip_windows=.
   WUP Stream LL v0.6g = v0.6f with WUPSTREAM_PIC_JIT on by default (0 = off, as v0.6e). The v0.6f A/B/C (2026-12-04,
   ~10-13 min each): the picture's age from hand-over to its frame's first packet went from 31.5 to 18.5 ms (medians),
   the program answered in 1.4 ms, 1 and 2 repeated pictures in 41k and 48k frames, no cut caused by it. A program that
   waits on its own clock after each wupstream_frame() (as the older capture programs did, one picture per 1/60 s)
   would answer late again and again; the library then turns PIC_JIT off by itself: when the picture was not there for
   PIC_AUTO_LATE or more of the PIC_AUTO_WIN frames, PIC_AUTO_WINS windows in a row, it prints [LL-PIC-JIT] off by
   itself and goes on as v0.6e. [LL-PIC-FINAL] ends with auto_off=. Use desktop_ll_dxgi_jit_default_xbox360_touch.c.
   WUP Stream LL v0.6f = v0.6e + WUPSTREAM_PIC_JIT=1: the program hands over its picture just before the encoder takes
   it, not a whole refresh earlier. wupstream_frame() returned as soon as the encoder took the picture, so the program
   came straight back with the next one, which then waited in w->pic until the next take: about 15 ms (the [THREAD]
   line's WUP= time, 15.4 ms in the v0.6e validation run). With the overlap prefetch that take is during the previous
   frame's send, another ~16.5 ms before this frame goes out. With PIC_JIT, wupstream_frame() also waits until the
   sender asks for the next picture: WUPSTREAM_PIC_JIT_MS (default 4) before the take, i.e. before the slot when the
   take is the prefetch in this send's spread, or before slot - LEAD when the frame is encoded on its own (that take
   then waits up to the same time for it). The picture is converted outside the lock into a second buffer and swapped
   in, so the sender never waits for the conversion and never copies half a picture. Always (diagnostic): [LL-PIC]
   every 3600 frames and [LL-PIC-FINAL] at close: handed over -> taken, taken -> sent, handed over -> sent (the
   picture's age when its frame goes out), the conversion, and with PIC_JIT how fast the program answered and how
   often it was late. Without the variable, sending is identical to v0.6e. The capture program decides how old the
   picture already is when it hands it over: desktop_ll_dxgi_jit_xbox360_touch.c measures that ([LL-CAPTURE-AGE]).
   WUP Stream LL v0.6e = v0.6d with WUPSTREAM_PAD_FILL on by default (0 = off, as v0.6c). The v0.6d A/B (2026-12-03,
   SR_SHORT=0 and a 2-refresh hole every 30 s, both with the LCD Filler pad app): without the filler 43 stalls + 18
   lost in 24 min (stalls at the holes 9, at Wi-Fi trouble 31); with it 0 stalls + 13 lost in 18 min (the lost ones are
   frames missing packets: the filler cannot help them), keyframes 2.42 -> 0.72/min. Every episode that ended with a
   real frame found the decoder still running (102 of 102). Cost: about half of the single empty frames were not
   needed (the real frame came 2-3 ms later, before the decoder's take): a repeated picture and one more frame queued,
   which a skip takes back; the pad's queue stayed at its normal size. With the old pad app (LCD Verified) nothing
   changes: it ignores 'S'.
   WUP Stream LL v0.6d = v0.6c + WUPSTREAM_PAD_FILL=1: turns on the pad's empty-frame filler (pad app LCD Filler 0.4,
   pad_lcd_sync_filler). Every stall in the v0.6a-v0.6c runs was the pad's decoder running dry for one refresh after a
   late frame: it takes the next frame at about line 420 of each refresh, and when it finds the queue empty twice in a
   row it stops for good; the frames that come after only pile up, and the watchdog asks for a keyframe 60 ms later. With
   the filler, when the queue is empty shortly before a take (lines 300-405 by default), the pad puts in an EMPTY frame:
   every macroblock P_Skip, an exact copy of the last picture (a refresh that would have repeated anyway), 10 bytes, the
   same bytes x264 sends for an unchanged picture (tools/skipframe). The late frame follows it and decodes right. The
   host only says it with every hello ('S': on/off, the lines, the most in a row, the frame); the pad does the rest and
   logs [FILL], [FILL-END], [FILL-STATS]. Default off. With the variable unset, everything else is identical to v0.6c
   (an old pad app ignores 'S'). WUPSTREAM_PAD_FILL_LINES=FIRST-LAST, _MAX (in a row, default 6, 0 = no limit) and
   _WAIT_MS (after the last real frame, default 0) are for tuning.
   WUP Stream LL v0.6c = v0.6b with WUPSTREAM_SR_SHORT on by default (0 = off, as v0.6a), and the short-queue rule
   now also needs the latest report below the cushion. The v0.6b A/B (2026-12-03, a 2-refresh hole every 30 s): without
   the rule each hole left the queue short for the whole 30 s and the next hole stalled the pad (32 interruptions in
   27 min, 16 at the holes); with it each hole was fixed by 2 refills in ~0.65 s (7 in 20 min, none at the holes, all
   at Wi-Fi trouble). 3 of its refills came when the queue had already come back by itself (the latest report said the
   cushion was there) and a skip had to take the extra frame away: the new condition. WUPSTREAM_SR_SHORT=1 keeps
   v0.6b's rule exactly (without that condition), to compare.
   WUP Stream LL v0.6b = v0.6a + WUPSTREAM_SR_SHORT=1: Smart Refill also refills when the pad's queue has been SHORT
   through 3 whole windows of reports (the fewest frames waiting in each below the cushion; normally the fewest equals
   it). The v0.6a validation run had the queue two frames short for ~29 s after Windows took the screen capture away
   (two refreshes went without a frame): the pad said 0, 1, 0, 1... waiting, and the old rule (two reports in a row
   with 1..cushion-1, checked just after each send, a 0 starting it over) never fired; it ended in a stall. The old rule
   stays; this one is added beside it. Always (diagnostic): [LL-LOW-QUEUE] begin/end lines (how long, how it ended:
   refill, itself, or the pad asking for a keyframe) and [LL-LOW-QUEUE-SUM] at close. Test only:
   WUPSTREAM_TEST_GAP_S=N sends no frame for 2 refreshes every N seconds ([TEST-GAP]), the same hole the capture loss
   made. Without the variables, sending is identical to v0.6a.
   WUP Stream LL v0.6a = v0.5k with the settings tested on hardware (2026-12-02/03) as defaults, so the launcher no
   longer has to set them. Each one can still be changed with its variable:
     WUPSTREAM_PHASE_FIX      default 3 (v0.5j tracker); 2, 1 or 0 for the older ones (0 = original; before, any value
                              below 2 meant 1)
     WUPSTREAM_PUMP_SEND      default 1 (v0.5k: read the pad while sending); 0 = v0.5j
     WUPSTREAM_BOOST          default 1 (v0.5e scheduling boost); 0 = off
     WUPSTREAM_LL_CUSHION     default 2 frames on the pad; 3 or 4 (with WUPSTREAM_LL_ADAPTIVE=1 the default stays 3)
     WUPSTREAM_SNDBUF_KB      default 128; 64..4096, or 0 = the system's (64 KB on Windows)
     WUPSTREAM_LL_OVERLAP     default 1 (encode the next frame while this one goes out); 0 = off. Off by itself with
                              the legacy WUPSTREAM_REFILL
     WUPSTREAM_LL_SMART_REFILL default 1; 0 = off. Off by itself when OVERLAP is off, with LL_ADAPTIVE=1 or with REFILL
     WUPSTREAM_LL_LEAD_MS     default 10 (was 5); 4..12
   Setting one of them to its old value explicitly still gives the old behaviour, and the same combinations are refused
   as before when both sides are set by hand. The start prints [LL-CONFIG]: every value, and whether it is the default.
   The traces (PHASE_TRACE, DEBUG, ...) stay off unless set.
   WUP Stream LL v0.5k = v0.5j + WUPSTREAM_PUMP_SEND=1: keep reading what the pad sends while waiting for the send slot
   and between the packets of the 4 ms spread. With the overlap prefetch (almost every frame), send_picture stopped
   reading at slot - LEAD (10 ms) and read again only after the spread: the socket went unread ~14 of every 16.7 ms.
   Input reports that came in then were read at slot + 4 ms (our phase + 7 ms) and stamped late by up to 14 ms: the
   v0.5j run found the late cluster at +6.7 ms, 99% of its readings read after such a gap. The pad's resend requests
   (NACKs) waited the same way. Before the stream starts (the PC reads all the time) all 64 readings of a window sit
   within 2-3 ms; while streaming they spread over ~11 ms. Reads stop 0.3 ms before the slot, so a resend cannot push
   the frame's first packet late. Without the variable, sending is identical to v0.5j. Either way, the close prints
   [LL-RX-GAP]: how often and how long the socket went unread.
   WUP Stream LL v0.5j = v0.5i + WUPSTREAM_PHASE_FIX=3: the v0.5g tracker, but it does not re-acquire to a LATE cluster
   while readings still sit at our phase, nor more than once in 2 minutes (see refresh_seen_hold). In the v0.5i A run
   it re-acquired 7 times, always about +5 ms later, and each time a new cluster showed up about +5 ms later again: the
   phase walked +27 ms in 6 minutes. That cluster moves with our own timing; the pad's refresh does not. Also, for any
   PHASE_FIX >= 2, the [PHASE] trace says how many readings sat at our phase (near=) and how many were read off the
   socket more than 2 ms after it was last seen empty (unc=; uncd= of them in the densest 4 ms), to find where that
   cluster comes from. Without the variable, or with PHASE_FIX=1 or 2, the tracker is identical to v0.5i.
   WUP Stream LL v0.5i = v0.5h + WUPSTREAM_SNDBUF_KB=64..4096: the socket's send buffer. While the pad's Wi-Fi is busy
   the router holds the PC's port (Ethernet flow control); packets wait in this buffer, and once it is full sendto fails
   with WSAEWOULDBLOCK and the packet is lost. Windows' default is 64 KB (~5 frames). What waits here reaches the pad in
   a burst once the hold ends, and the pad's ring is 158 KB: keep it small. Without the variable, the system default
   stays (= v0.5h).
   WUP Stream LL v0.5h = v0.5g + WUPSTREAM_LL_CUSHION=2..4: how many frames are kept waiting on the pad (each one is
   16.7 ms later on screen). The skip (more than the cushion waited through two refreshes) and Smart Refill (1 to
   cushion-1 waiting in two reports) both follow it. Without the variable, or with 3, behaviour is identical to v0.5g.
   WUP Stream LL v0.5g = v0.5f + WUPSTREAM_PHASE_FIX=2: the v0.5f tracker, holding still through Wi-Fi congestion (see
   refresh_seen_hold). WUPSTREAM_PHASE_FIX=1 is v0.5f's tracker, unchanged; without the variable, the original tracker.
   WUP Stream LL v0.5f = v0.5e +WUPSTREAM_PHASE_FIX: a phase tracker that a late input report cannot move by half a
   refresh (see refresh_seen_fixed). Without WUPSTREAM_PHASE_FIX, behaviour is identical to v0.5e.
   WUP Stream LL v0.5e = v0.5b +(1) WUPSTREAM_BOOST: process/thread scheduling boost, MMCSS and opt-out of Windows 11
   power/timer throttling; (2) diagnostics: thread CPU cycles and encoded bytes in [LL-ENC-SLOW]; (3) WUPSTREAM_PHASE_TRACE:
   one [PHASE] line per 64 input packets. With none of the new env vars set, behaviour is identical to v0.5b.
   WUP Stream LL v0.3a - experimental encoder worker, based on supplied 2026-11-30 source. */
/* libwupstream: the PC side of wupstream's stream (protocol: pad/stream/stream.c). Video is x264 with the GamePad patch
 * (x264-drh-mode.patch: no slice headers, no planar prediction), set up as Sunshine for the GamePad did it, which
 * played on the real pad; each frame's slice data, without start code, NAL header and emulation prevention bytes,
 * goes in UDP packets straight into the pad's decoder ring. */
#include "wupstream.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <x264.h>
#include <pthread.h>
#include <time.h>
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
typedef int socklen_t;
static double now(void) { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / f.QuadPart; }
static void nap(void) { Sleep(1); }
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#define closesocket close
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void nap(void) { struct timespec t = { 0, 1000000 }; nanosleep(&t, 0); }
#endif

/* v0.6f: a time spread in 1 ms steps (the last step: 60 ms or more), for the picture's age */
#define PIC_BINS 61
#define PIC_AUTO_WIN 300   /* v0.6g: PIC_JIT turns itself off when the picture was not there for the take (a repeated */
#define PIC_AUTO_LATE 30   /*        picture) in PIC_AUTO_LATE+ of PIC_AUTO_WIN frames, PIC_AUTO_WINS windows in a row */
#define PIC_AUTO_WINS 3    /*        (v0.6f runs: 1-2 in ~45k frames; a program on its own 60 Hz clock: most frames) */
typedef struct { unsigned n, h[PIC_BINS]; double sum, max; } pic_stat;
static void pic_add(pic_stat *s, double ms) {
    if (ms < 0) ms = 0;
    int b = (int)ms;
    s->h[b < PIC_BINS ? b : PIC_BINS - 1]++;
    s->n++; s->sum += ms;
    if (ms > s->max) s->max = ms;
}
static double pic_pct(const pic_stat *s, double p) {           /* (the middle of the step that holds it) */
    unsigned want = (unsigned)(s->n * p), k = 0;
    for (int b = 0; b < PIC_BINS; b++) if ((k += s->h[b]) > want) return b + 0.5;
    return PIC_BINS - 0.5;
}

struct wupstream {
    int sock;
    struct sockaddr_in pad;
    x264_t *enc;
    x264_picture_t pic, enc_pic;
    x264_picture_t pic_back; int pic_back_ready;             /* v0.6f: PIC_JIT converts here, outside the lock */
    int pic_jit, pic_want, pic_asked;                        /* v0.6f: WUPSTREAM_PIC_JIT; asked for the next picture */
    double pic_jit_s, pic_at, enc_pic_at, pic_want_at;       /* v0.6f: how early it asks; handed over; of the job; asked */
    pic_stat ps_wait, ps_hold, ps_age, ps_conv, ps_answer;   /* v0.6f: handed->taken, taken->sent, handed->sent, ... */
    unsigned pic_frames, pic_new, pic_asks, pic_late_prefetch, pic_take_waited, pic_take_late;
    unsigned pic_win_late0, pic_bad_wins; int pic_auto_off;  /* v0.6g: PIC_JIT turns itself off for a late program */
    pthread_t enc_thread;
    int sync_ready, pic_ready, enc_pic_ready, enc_started;
    int enc_pending, enc_done, enc_result, enc_nn;
    x264_nal_t *enc_nal;
    double enc_wall_ms, enc_cpu_ms, enc_submit_at, enc_dispatch_ms;
    double enc_cyc_m, ll_cyc_ok_sum, ll_bytes_ok_sum;         /* v0.5e: thread cycles (millions) of the last encode; averages over encodes <= 20 ms */
    unsigned ll_cyc_ok_n, ll_ok_n;
    unsigned ll_jobs, ll_cpu_valid, ll_wall20, ll_pump_waits;
    double ll_wall_sum, ll_wall_max, ll_cpu_sum, ll_cpu_max;
    double ll_dispatch_sum, ll_dispatch_max;
    double ll_lead;
    int ll_overlap_enabled, ll_prefetched;
    uint32_t ll_prefetch_frame;
    double ll_prev_tx_start, ll_prev_tx_end, ll_enc_finish_at;
    unsigned ll_prefetch_submitted, ll_prefetch_used, ll_overlap_jobs;
    double ll_overlap_ms, ll_overlap_max, ll_prefetch_age_max;
    FILE *dump;
    uint32_t frame, aseq;
    int keyframe, gone, have;
    int manual_idr_pending;
    double last_in, last_hello, last_key, next;
    uint8_t report[128], *slices, apart[16];
    int napart, center[4];                                /* (the sticks at rest) */
    /* the pad's screen refresh, as it reports it: a recent refresh in our time, the period; a window of measurements */
    double vbase, vper, win_min, win_max, win_t0, phase, wait_t;
    int win_n, locked, wait_cur, wait_prev, skips, extra;
    int wait_over, skip_windows;                           /* v0.6h: whole windows in a row above the cushion; needed */
    double win_e[64];                                      /* v0.5f: this window's readings (WUPSTREAM_PHASE_FIX) */
    int phase_far, phase_reacq;                            /* v0.5f: windows in a row far from our phase; re-acquisitions */
    double phase_far_est;                                  /* v0.5g: the offset those far windows agree on */
    int phase_noisy_run, phase_holds;                      /* v0.5g: windows in a row without a clear cluster; holds */
    double rx_drained_at;                                  /* v0.5j: when the socket was last read empty */
    int rx_unc;                                            /* v0.5j: this reading waited unseen for over 2 ms */
    double win_u[64]; int win_nu;                          /* v0.5j: this window's readings with rx_unc */
    double phase_late_at;                                  /* v0.5j: the last late re-acquisition */
    int phase_late_held;                                   /* v0.5j: far-late windows not followed (PHASE_FIX=3) */
    unsigned pk_wait_pumps, pk_spread_pumps;               /* v0.5k: reads while waiting for the slot / between packets */
    unsigned rx_pumps, rx_gap2, rx_gap5;                   /* v0.5k: reads while streaming; the socket unread >2 / >5 ms */
    double rx_gap_max, rx_gap_sum2, rx_first;              /* v0.5k: longest; time in gaps >2 ms; first counted read */
    double sq_t; int sq_cur, sq_idr;                       /* v0.6b: this window of reports: start, fewest waiting, IDR asked */
    int lq_run, lq_since_refill, lq_on, lq_windows, lq_refills;   /* v0.6b: short windows in a row; an episode */
    double lq_first_t;                                     /* v0.6b: start of the episode's first short window */
    int lq_n, lq_end_refill, lq_end_itself, lq_end_idr;    /* v0.6b: episodes, and how they ended */
    double lq_total, lq_max;
    unsigned sr_by_windows;                                /* v0.6b: refills sent by the window rule */
    double tg_last; int tg_count;                          /* v0.6b: WUPSTREAM_TEST_GAP_S */
    uint8_t fill_msg[48]; int fill_msg_len, fill_on;       /* v0.6d: 'S', sent with every hello (WUPSTREAM_PAD_FILL) */
    const char *fill_why;                                  /* v0.6d: why it is off although asked for */

    /* LL v0.4a adaptive buffer */
    int ll_adaptive, ll_cushion;
    int ll_cushion_base;                                   /* v0.5h: WUPSTREAM_LL_CUSHION (default 3) */
    double ll_buf_clean_since, ll_buf_report_at;
    unsigned ll_buf_low_entries, ll_buf_restores;
    unsigned ll_risk_idr, ll_risk_guard;
    unsigned ll_risk_queue, ll_risk_gap;
    double ll_buf_clean_max;

    /* LL v0.4c Smart Refill */
    int ll_smart_refill;
    unsigned ll_sr_pending, ll_sr_low_reports;
    double ll_sr_report_at, ll_sr_last;
    unsigned ll_sr_candidates, ll_sr_sent;
    unsigned ll_sr_not_ready, ll_sr_no_slot;
    unsigned ll_sr_overrun;

    /* LL v0.4d bounded wait diagnostics */
    unsigned ll_sr_absent, ll_sr_busy;
    unsigned ll_sr_waited, ll_sr_wait_ready;
    unsigned ll_sr_recheck;
    double ll_sr_wait_max;
    int ll_sr_follow_pending;
    pthread_t thread; pthread_mutex_t mu; pthread_cond_t cv;  /* the sender; mu guards everything here */
    int fresh, took, have_pic, quit, started, sent, repeats;
    /* Diagnostico opcional del intervalo entre llamadas a pump(). */
    double pump_last, pump_gap_max;
    double nack_pump_prev;
    unsigned nack_wire_prev_stamp;
    double nack_wire_prev_host;
    int nack_wire_seen;
    unsigned pump_calls, pump_gt5, pump_gt10, pump_gt20;
    struct { uint32_t frame; int len, idr; uint8_t *data; } kept[8];
    /* Tiempos del intento original de envio, por fotograma/fragmento. */
    double pkt_attempt_at[8][256];
    uint32_t pkt_attempt_frame[8];   /* the last frames, to send lost packets again */
    int resent, drop, rumble, rumble_sent, mic, light, light_pad;   /* light: the backlight, 1..6 | keep << 7 (in every hello) */
    int16_t micbuf[48000]; int mic_w, mic_n;                 /* the last second of the microphone */            /* frames waiting on the pad: this refresh, the last */
};

static void put(wupstream *w, const void *d, int n) {
    int sent = sendto(w->sock, (const char *)d, n, 0,
                      (struct sockaddr *)&w->pad, sizeof w->pad);

    if (sent != n && getenv("WUPSTREAM_SEND_TRACE")) {
#ifdef _WIN32
        int err = sent < 0 ? WSAGetLastError() : 0;
        fprintf(stderr,
                "[UDP-SEND-ERROR] host_frame=%u expected=%d sent=%d wsa_error=%d\n",
                w->frame, n, sent, err);
#else
        fprintf(stderr,
                "[UDP-SEND-ERROR] host_frame=%u expected=%d sent=%d\n",
                w->frame, n, sent);
#endif
    }
}
/* v0.6d: the pad's empty-frame filler. The frame: every macroblock P_Skip (no motion, no residual), CABAC with
   cabac_init_idc 0 and the slice QP that x264-drh-mode.patch fixes at 32, no slice header: always these bytes for
   854x480 (54 x 30 macroblocks). tools/skipframe makes it and checks it against x264 with this file's settings: x264
   sends exactly this for an unchanged picture (the last byte's low bit is free in x264's flush; it alternates). */
#if WUPSTREAM_W != 854 || WUPSTREAM_H != 480
#error "the pad filler's empty frame is for 854x480 (54 x 30 macroblocks): make it again with tools/skipframe"
#endif
static const uint8_t pad_fill_frame[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0x7c, 0xc0 };
/* 'S' 1 on n, u16 wait-ms, u16 first line, u16 last line, u8 most in a row (0 = no limit), 0, then the n bytes */
static int pad_fill_setup(wupstream *w) {
    int on = 1, wait_ms = 0, lo = 300, hi = 405, max = 6;     /* v0.6e: on unless WUPSTREAM_PAD_FILL=0 */
    const char *s = getenv("WUPSTREAM_PAD_FILL");
    if (s && s[0]) on = atoi(s) > 0;
    if ((s = getenv("WUPSTREAM_PAD_FILL_LINES")) && s[0]) {
        char tail = 0;
        if (sscanf(s, "%d-%d%c", &lo, &hi, &tail) != 2 || lo < 0 || hi < lo || hi > 520) {
            fprintf(stderr, "[LL-ERROR] PAD_FILL_LINES must be FIRST-LAST with 0 <= FIRST <= LAST <= 520 (default 300-405)\n");
            return 0;
        }
    }
    if ((s = getenv("WUPSTREAM_PAD_FILL_WAIT_MS")) && s[0]) {
        char *e; long v = strtol(s, &e, 10);
        if (e == s || *e || v < 0 || v > 200) {
            fprintf(stderr, "[LL-ERROR] PAD_FILL_WAIT_MS must be between 0 and 200 (default 0)\n");
            return 0;
        }
        wait_ms = (int)v;
    }
    if ((s = getenv("WUPSTREAM_PAD_FILL_MAX")) && s[0]) {
        char *e; long v = strtol(s, &e, 10);
        if (e == s || *e || v < 0 || v > 60) {
            fprintf(stderr, "[LL-ERROR] PAD_FILL_MAX must be between 0 (no limit) and 60 (default 6)\n");
            return 0;
        }
        max = (int)v;
    }
    w->fill_why = NULL;
    if (on && getenv("WUPSTREAM_X264")) {             /* (other x264 settings may make other bytes for the same thing) */
        on = 0;
        w->fill_why = "WUPSTREAM_X264 is set: the empty frame might not match the encoder's settings";
    }
    uint8_t *m = w->fill_msg;
    int n = (int)sizeof pad_fill_frame;
    m[0] = 'S'; m[1] = 1; m[2] = (uint8_t)on; m[3] = (uint8_t)n;
    m[4] = (uint8_t)wait_ms; m[5] = (uint8_t)(wait_ms >> 8);
    m[6] = (uint8_t)lo; m[7] = (uint8_t)(lo >> 8); m[8] = (uint8_t)hi; m[9] = (uint8_t)(hi >> 8);
    m[10] = (uint8_t)max; m[11] = 0;
    memcpy(m + 12, pad_fill_frame, (size_t)n);
    w->fill_msg_len = 12 + n;
    w->fill_on = on;
    return 1;
}
/* The pad's screen refreshes every 16.683 ms on its own clock (59.94 Hz), and its decoder wants exactly one frame per
   refresh, at a steady point of it: frames that drift through the refresh tear at the top, and one that comes after a
   refresh went without stops the decoder (measured on the pad; Nintendo's driver locks the pad's screen to the console's
   frames instead: LVC 0x17cac). So every input packet says how long ago the pad's screen refreshed, and frames are sent
   in step with that. The network's delay only ever makes a measurement late: the earliest of each 64 counts. */
#define PERIOD 0.0166833
#define CUSHION 4                                             /* (v0.5h: unused; the cushion is w->ll_cushion_base, WUPSTREAM_LL_CUSHION) */

/* LL v0.4a: conservative adaptive queue threshold.
   Never refill or discard an encoded picture here. */

static void ll_buffer_change(wupstream *w, int target,
                             const char *reason,
                             unsigned pending,
                             double gap_ms) {
    if (w->ll_cushion == target) return;

    fprintf(stderr,
        "[LL-BUFFER] frame=%u cushion=%d->%d "
        "reason=%s pending=%u gap=%.2fms\n",
        w->frame, w->ll_cushion, target,
        reason, pending, gap_ms);

    if (target == 3) w->ll_buf_low_entries++;
    else w->ll_buf_restores++;

    w->ll_cushion = target;
}

static void ll_buffer_observe(wupstream *w,
                              double t,
                              unsigned flags) {
    if (!w->ll_adaptive) return;

    unsigned pending = (flags >> 1) & 7;
    int need_idr = (flags & 1) != 0;

    double gap_ms = w->ll_buf_report_at > 0
        ? (t - w->ll_buf_report_at) * 1000.0
        : 0.0;

    w->ll_buf_report_at = t;

    const char *risk = NULL;

    if (need_idr)
        risk = "idr-request";
    else if (w->frame <= 10 ||
             w->last_key <= 0 ||
             t - w->last_key < 1.0)
        risk = "idr-guard";
    else if (pending <= 1)
        risk = "low-queue";
    else if (gap_ms > 40.0)
        risk = "report-gap";

    if (risk) {
        if (!strcmp(risk, "idr-request"))
            w->ll_risk_idr++;
        else if (!strcmp(risk, "idr-guard"))
            w->ll_risk_guard++;
        else if (!strcmp(risk, "low-queue"))
            w->ll_risk_queue++;
        else if (!strcmp(risk, "report-gap"))
            w->ll_risk_gap++;

        w->ll_buf_clean_since = 0;
        ll_buffer_change(w, 4, risk,
                         pending, gap_ms);
        return;
    }

    if (w->ll_buf_clean_since <= 0)
        w->ll_buf_clean_since = t;

    double clean = t - w->ll_buf_clean_since;

    if (clean > w->ll_buf_clean_max)
        w->ll_buf_clean_max = clean;

    if (w->ll_cushion == 4 && clean >= 5.0) {
        ll_buffer_change(w, 3, "stable-5s",
                         pending, gap_ms);
    }
}

static unsigned i_intervals, i_gt20, i_gt50, i_gt75;
static double i_sum_ms, i_max_ms;

static int phase_trace(void) { static int v = -1; if (v < 0) v = getenv("WUPSTREAM_PHASE_TRACE") != NULL; return v; }
static int phase_fix(void) {   /* 0: original tracker; 1: v0.5f; 2: v0.5g, holds through noise; 3 (or more): v0.5j */
    static int v = -1;
    if (v < 0) {                                                     /* v0.6a: 3 unless set; 0 is the original */
        const char *s = getenv("WUPSTREAM_PHASE_FIX");
        v = !s || !s[0] ? 3 : atoi(s) >= 3 ? 3 : atoi(s) <= 0 ? 0 : atoi(s);
    }
    return v;
}
/* v0.5k: read the pad while waiting for the send slot and between packets (WUPSTREAM_PUMP_SEND=1) */
#define PK_EVERY 0.00025   /* in the last 2 ms before the slot (a spin), read at most every 0.25 ms */
#define PK_GUARD 0.0003    /* and not in the last 0.3 ms: a resend must not push the frame's first packet late */
static int pump_send(void) {
    static int v = -1;
    if (v < 0) { const char *s = getenv("WUPSTREAM_PUMP_SEND"); v = !s || !s[0] || atoi(s) > 0; }   /* v0.6a: on unless 0 */
    return v;
}
/* v0.6b: the pad's queue SHORT: through a whole window of reports (>= one refresh) the fewest frames waiting stayed
   below the cushion; normally the fewest equals it (it drops at each refresh, and our next frame brings it back). A
   late frame dips one window; a refresh that got no frame keeps it short until something adds one. */
#define PB_SHORT_WIN 3
static int sr_short(void) {      /* Smart Refill also refills on PB_SHORT_WIN short windows: */
    static int v = -1;           /* v0.6c: 2 (default) = and the latest report below the cushion; 1 = v0.6b; 0 = off */
    if (v < 0) {
        const char *s = getenv("WUPSTREAM_SR_SHORT");
        v = !s || !s[0] ? 2 : atoi(s) <= 0 ? 0 : atoi(s) == 1 ? 1 : 2;
    }
    return v;
}
static double test_gap_s(void) { /* WUPSTREAM_TEST_GAP_S=N: a test hole of 2 refreshes every N seconds; 0 = never */
    static double v = -1;
    if (v < 0) { const char *s = getenv("WUPSTREAM_TEST_GAP_S"); v = s ? atof(s) : 0; if (!(v > 0)) v = 0; }
    return v;
}
static void lowq_end(wupstream *w, double t, const char *how) {
    double ms = (t - w->lq_first_t) * 1000.0;
    fprintf(stderr, "[LL-LOW-QUEUE] end frame=%u after=%.0fms windows=%d refills=%d how=%s\n",
            w->frame, ms, w->lq_windows, w->lq_refills, how);
    w->lq_n++; w->lq_total += ms;
    if (ms > w->lq_max) w->lq_max = ms;
    if (!strcmp(how, "refill")) w->lq_end_refill++;
    else if (!strcmp(how, "idr")) w->lq_end_idr++;
    else if (strcmp(how, "close")) w->lq_end_itself++;           /* ("close": still short when the stream ended) */
    w->lq_on = 0;
}
static void lowq_window_end(wupstream *w, double t) {   /* a whole window of reports ended; t: now */
    if (w->frame <= 10 || w->sq_t <= 0) { w->lq_run = w->lq_since_refill = 0; return; }
    if (w->sq_idr) {                                     /* the pad asked for a keyframe: its queue starts over */
        if (w->lq_on) lowq_end(w, t, "idr");
        w->lq_run = w->lq_since_refill = 0;
        return;
    }
    if (w->sq_cur < w->ll_cushion) {
        if (!w->lq_run && !w->lq_on) w->lq_first_t = w->sq_t;
        w->lq_run++; w->lq_since_refill++;
        if (w->lq_on) w->lq_windows++;
        else if (w->lq_run >= PB_SHORT_WIN) {
            w->lq_on = 1; w->lq_windows = w->lq_run; w->lq_refills = 0;
            fprintf(stderr, "[LL-LOW-QUEUE] begin frame=%u fewest=%d cushion=%d windows=%d\n",
                    w->frame, w->sq_cur, w->ll_cushion, w->lq_run);
        }
    } else {
        if (w->lq_on) lowq_end(w, t, w->lq_refills ? "refill" : "itself");
        w->lq_run = w->lq_since_refill = 0;
    }
}
static int cmp_double(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }

/* v0.5f (WUPSTREAM_PHASE_FIX): the original tracker below folds each reading into +-half a period. A report that
   the network held more than 8.3 ms (half a refresh) folds to the EARLY side, becomes the window's "earliest", and moves
   our idea of the pad's refresh by about half a period; vper then leaves its +-0.2% range and is reset. In the v0.5e
   control run that happened in 1787 of 2834 windows, and 725 of the 778 skipped refreshes came right after one.
   Here: a reading folds to [-1/4, +3/4) of a period (delays up to 12.5 ms stay late, as they are); the 4th earliest of
   the window is used, not the earliest (up to 3 stray readings are ignored); a locked tracker moves at most 0.5 ms per
   window (the clocks drift by microseconds a window); an offset over 2 ms is taken whole only when 6 windows in a row
   (~2 s) agree, which is a real change of the pad's timing, not the network. */
#define PFIX_LO 0.25
#define PFIX_K 4
#define PFIX_SLEW 0.0005
#define PFIX_FAR 0.002
#define PFIX_REACQ 6
static void refresh_seen_fixed(wupstream *w, double t) {
    if (!w->vper) { w->vper = PERIOD; w->vbase = t; w->win_n = 0; w->phase_far = 0; }
    double e = fmod(t - w->vbase, w->vper);
    if (e < -PFIX_LO * w->vper) e += w->vper;
    if (e >= (1 - PFIX_LO) * w->vper) e -= w->vper;
    if (!w->win_n) w->win_t0 = t;
    w->win_e[w->win_n] = e;
    if (++w->win_n < 64) return;
    qsort(w->win_e, 64, sizeof w->win_e[0], cmp_double);
    double est = w->locked ? w->win_e[PFIX_K - 1] : w->win_e[0], corr = est;
    int reacq = 0;
    if (w->locked) {
        if (fabs(est) > PFIX_FAR && ++w->phase_far >= PFIX_REACQ) { w->phase_far = 0; reacq = 1; w->phase_reacq++; }
        else {
            if (fabs(est) <= PFIX_FAR) w->phase_far = 0;
            if (corr > PFIX_SLEW) corr = PFIX_SLEW;
            if (corr < -PFIX_SLEW) corr = -PFIX_SLEW;
        }
    }
    double periods = (t - w->win_t0) / w->vper, adj = 0.0;
    if (w->locked && !reacq && periods > 4) { adj = 0.1 * corr / periods; w->vper += adj; }
    int clamped = 0;
    if (w->vper < PERIOD * 0.998 || w->vper > PERIOD * 1.002) { w->vper = PERIOD; clamped = 1; }
    if (phase_trace())
        fprintf(stderr, "[PHASE] t=%.3f span=%.3fs min=%+.3fms max=%+.3fms spread=%.3fms vper=%.5fms adj_ppm=%+.1f locked=%d"
                        " est=%+.3fms corr=%+.3fms far=%d%s%s\n",
                t, t - w->win_t0, w->win_e[0] * 1000.0, w->win_e[63] * 1000.0, (w->win_e[63] - w->win_e[0]) * 1000.0,
                w->vper * 1000.0, adj / w->vper * 1e6, w->locked, est * 1000.0, corr * 1000.0, w->phase_far,
                reacq ? " REACQ" : "", clamped ? " VPER-RESET" : "");
    w->vbase += corr;
    w->vbase += floor((t - w->vbase) / w->vper) * w->vper;
    w->win_n = 0; w->locked = 1;
}

/* v0.5g (WUPSTREAM_PHASE_FIX=2): v0.5f, plus it holds through Wi-Fi congestion. In the v0.5f A/B the Wi-Fi had bursts
   of 2-5 s where input reports came late and with gaps of up to 33 ms: a window's readings then spread over the whole
   refresh (min ~-4.1 ms, max ~+12.4 ms) and say nothing of the pad's phase, yet v0.5f slewed on them, dragged vper
   down by up to 2000 ppm and re-acquired to a wrong phase (all 7 of its re-acquisitions). Here:
   - a window is "dense" when its densest 4 ms of the refresh (measured around the circle, so a cluster that straddles
     the fold still counts) holds at least 32 of its 64 readings (normal jitter: ~90%; readings spread evenly: ~25-40%);
     WUPSTREAM_PHASE_DENSE=n changes the 32; the start of that cluster (estc) is where the far logic looks;
   - a window that is not dense changes nothing: vbase and vper are kept (HOLD); the clocks drift by microseconds a
     window, so seconds of holding cost nothing;
   - within 2 ms: slew by at most 0.5 ms, as v0.5f, and correct vper, 3x more gently than v0.5f;
   - further than 2 ms: nothing moves (FAR) until the dense windows agree (each within 1.5 ms of the one before) for
     ~2 s when the offset is early (the network cannot make a reading early) or ~5 s when it is late (a run of delayed
     reports can); then the current offset is taken whole (REACQ);
   - after ~10 s with no dense window, a near estimate is followed again (the 32 may not suit this network). */
#define PG_DENSE_W 0.004
#define PG_DENSE_MIN 32
#define PG_REACQ_EARLY 6
#define PG_REACQ_LATE 15
#define PG_AGREE 0.0015
#define PG_NOISY_MAX 30
#define PG_VPER_GAIN 0.03
/* v0.5j (WUPSTREAM_PHASE_FIX=3): a far window whose dense cluster is LATE is not counted toward a re-acquisition
   - while at least 4 of its readings (PFIX_K: v0.5f's "up to 3 strays") sit at our phase, from -1 to +2 ms: the
     network can only delay a reading, so readings there mean the pad's refresh is not later than we think;
   - or within 2 minutes of the last late re-acquisition, so one bad jump cannot become a walk.
   Early clusters, near windows and HOLD are as v0.5g. */
#define PJ_NEAR_LO 0.001
#define PJ_NEAR_HI 0.002
#define PJ_NEAR_MIN PFIX_K
#define PJ_LATE_COOL 120.0
#define PJ_UNC 0.002                                          /* a reading read off the socket this long after it was
                                                                 last seen empty may have waited there unseen */
static int phase_dense_min(void) {
    static int v = -1;
    if (v < 0) { const char *s = getenv("WUPSTREAM_PHASE_DENSE"); int n = s ? atoi(s) : 0; v = n > 0 && n <= 64 ? n : PG_DENSE_MIN; }
    return v;
}
static void refresh_seen_hold(wupstream *w, double t) {
    if (!w->vper) { w->vper = PERIOD; w->vbase = t; w->win_n = 0; w->phase_far = 0; w->phase_noisy_run = 0; }
    double e = fmod(t - w->vbase, w->vper);
    if (e < -PFIX_LO * w->vper) e += w->vper;
    if (e >= (1 - PFIX_LO) * w->vper) e -= w->vper;
    if (!w->win_n) { w->win_t0 = t; w->win_nu = 0; }
    w->win_e[w->win_n] = e;
    if (w->rx_unc) w->win_u[w->win_nu++] = e;                    /* v0.5j: (diagnostic) */
    if (++w->win_n < 64) return;
    qsort(w->win_e, 64, sizeof w->win_e[0], cmp_double);
    double est = w->win_e[PFIX_K - 1], corr = 0.0, adj = 0.0;
    double periods = (t - w->win_t0) / w->vper;
    /* the densest 4 ms of the refresh, around the circle (a cluster may straddle the fold): its first reading is the
       cluster's earliest, estc; dens = how many readings it holds */
    int dens = 0, best = 0;
    for (int i = 0, j = 0; i < 64; i++) {
        if (j < i) j = i;
        while (j < i + 64) {
            double ej = w->win_e[j % 64] + (j >= 64 ? w->vper : 0.0);
            if (ej - w->win_e[i] > PG_DENSE_W) break;
            j++;
        }
        if (j - i > dens) { dens = j - i; best = i; }
    }
    double estc = w->win_e[best];
    if (estc < -PFIX_LO * w->vper) estc += w->vper;
    if (estc >= (1 - PFIX_LO) * w->vper) estc -= w->vper;
    int dense = dens >= phase_dense_min();
    /* v0.5j: readings at our phase; of the ones that may have waited unseen, how many fell in the dense 4 ms */
    int n_near = 0, uncd = 0;                                    /* (not "near": an empty macro on Windows) */
    for (int i = 0; i < 64; i++) n_near += w->win_e[i] >= -PJ_NEAR_LO && w->win_e[i] <= PJ_NEAR_HI;
    for (int i = 0; i < w->win_nu; i++) {
        double d = w->win_u[i] - estc;
        if (d < 0) d += w->vper;
        uncd += d <= PG_DENSE_W;
    }
    if (dense) w->phase_noisy_run = 0; else w->phase_noisy_run++;
    const char *state = "";
    if (!w->locked) { corr = dense ? estc : w->win_e[0]; state = " ACQ"; }
    else if (fabs(estc) <= PFIX_FAR && (dense || w->phase_noisy_run > PG_NOISY_MAX)) {
        w->phase_far = 0;                                           /* near: as v0.5f, on the 4th earliest */
        corr = est > PFIX_SLEW ? PFIX_SLEW : est < -PFIX_SLEW ? -PFIX_SLEW : est;
        /* vper learns 3x slower than v0.5f: the slew keeps the phase anyway, and a calm vper is what carries us
           through HOLD and FAR (with v0.5f's 0.1, heavy jitter walked it by +-600 ppm: 0.2 ms of drift a window) */
        if (periods > 4) { adj = PG_VPER_GAIN * corr / periods; w->vper += adj; }
    } else if (!dense) { state = " HOLD"; w->phase_holds++; }
    else if (phase_fix() >= 3 && estc > 0 &&
             (n_near >= PJ_NEAR_MIN || (w->phase_late_at > 0 && t - w->phase_late_at < PJ_LATE_COOL))) {
        w->phase_far = 0; state = " LATE-HELD"; w->phase_late_held++;   /* v0.5j: nothing moves, the run starts over */
    } else {
        /* consecutive far windows must agree with the one before (within 1.5 ms): an offset that creeps (vper a bit
           off while nothing moves) still counts; it is taken where it is now, not as an average */
        if (w->phase_far && fabs(estc - w->phase_far_est) <= PG_AGREE) w->phase_far++;
        else w->phase_far = 1;
        w->phase_far_est = estc;
        if (w->phase_far >= (estc < 0 ? PG_REACQ_EARLY : PG_REACQ_LATE)) {
            corr = estc; w->phase_far = 0; w->phase_reacq++; state = " REACQ";
            if (estc > 0) w->phase_late_at = t;                         /* v0.5j */
        } else state = " FAR";
    }
    int clamped = 0;
    if (w->vper < PERIOD * 0.998 || w->vper > PERIOD * 1.002) { w->vper = PERIOD; clamped = 1; }
    if (phase_trace())
        fprintf(stderr, "[PHASE] t=%.3f span=%.3fs min=%+.3fms max=%+.3fms spread=%.3fms vper=%.5fms adj_ppm=%+.1f locked=%d"
                        " est=%+.3fms estc=%+.3fms corr=%+.3fms far=%d dens=%d near=%d unc=%d uncd=%d%s%s\n",
                t, t - w->win_t0, w->win_e[0] * 1000.0, w->win_e[63] * 1000.0, (w->win_e[63] - w->win_e[0]) * 1000.0,
                w->vper * 1000.0, adj / w->vper * 1e6, w->locked, est * 1000.0, estc * 1000.0, corr * 1000.0, w->phase_far, dens,
                n_near, w->win_nu, uncd, state, clamped ? " VPER-RESET" : "");
    w->vbase += corr;
    w->vbase += floor((t - w->vbase) / w->vper) * w->vper;
    w->win_n = 0; w->locked = 1;
}

static void refresh_seen(wupstream *w, double t) {
    if (phase_fix() >= 2) { refresh_seen_hold(w, t); return; }
    if (phase_fix()) { refresh_seen_fixed(w, t); return; }
    if (!w->vper) { w->vper = PERIOD; w->vbase = t; w->win_n = 0; }
    double e = fmod(t - w->vbase, w->vper);
    if (e > w->vper / 2) e -= w->vper;
    if (e < -w->vper / 2) e += w->vper;
    if (!w->win_n) { w->win_min = e; w->win_max = e; w->win_t0 = t; }
    else { if (e < w->win_min) w->win_min = e; if (e > w->win_max) w->win_max = e; }
    if (++w->win_n < 64) return;
    double periods = (t - w->win_t0) / w->vper;
    double adj = 0.0;
    if (w->locked && periods > 4) { adj = 0.1 * w->win_min / periods; w->vper += adj; }      /* (its clock against ours) */
    int clamped = 0;
    if (w->vper < PERIOD * 0.998 || w->vper > PERIOD * 1.002) { w->vper = PERIOD; clamped = 1; }
    if (phase_trace())    /* v0.5e: min = how late our phase estimate was this window (it is added to vbase); spread = max - min of the window */
        fprintf(stderr, "[PHASE] t=%.3f span=%.3fs min=%+.3fms max=%+.3fms spread=%.3fms vper=%.5fms adj_ppm=%+.1f locked=%d%s\n",
                t, t - w->win_t0, w->win_min * 1000.0, w->win_max * 1000.0, (w->win_max - w->win_min) * 1000.0,
                w->vper * 1000.0, adj / w->vper * 1e6, w->locked, clamped ? " VPER-RESET" : "");
    w->vbase += w->win_min;
    w->vbase += floor((t - w->vbase) / w->vper) * w->vper;                     /* (kept near now) */
    w->win_n = 0; w->locked = 1;
}
static void send_packet(wupstream *w, int j, int q) {            /* packet q of kept frame j */
    /* Diagnostico: bloquear un unico fragmento de un fotograma.
       Incluye envio inicial y retransmisiones NACK. */
    const char *target = getenv("WUPSTREAM_DROP_TARGET");
    unsigned target_frame, target_packet;
    char extra;

    if (target &&
        sscanf(target, "%u:%u%c",
               &target_frame, &target_packet, &extra) == 2 &&
        w->kept[j].frame == target_frame &&
        (unsigned)q == target_packet) {

        static int announced = 0;

        if (!announced) {
            fprintf(stderr,
                "[DROP-TARGET] frame=%u packet=%u "
                "initial and NACK retries suppressed\n",
                target_frame, target_packet);
            announced = 1;
        }

        return;
    }

    uint8_t pkt[16 + 1400] = { 'V', (uint8_t)w->kept[j].idr };
    int off = q * 1400, n = w->kept[j].len - off < 1400 ? w->kept[j].len - off : 1400;
    memcpy(pkt + 4, &w->kept[j].frame, 4); memcpy(pkt + 8, &off, 4); memcpy(pkt + 12, &w->kept[j].len, 4);
    memcpy(pkt + 16, w->kept[j].data + off, n);
    put(w, pkt, 16 + n);
}
static void pump(wupstream *w) {                               /* what the pad sent; a hello now and then */
    const int nack_pump_trace =
        getenv("WUPSTREAM_NACK_PUMP_TRACE") != NULL;
    double pump_enter = nack_pump_trace ? now() : 0.0;
    double pump_gap_ms =
        nack_pump_trace && w->nack_pump_prev > 0.0
        ? (pump_enter - w->nack_pump_prev) * 1000.0
        : -1.0;
    if (nack_pump_trace)
        w->nack_pump_prev = pump_enter;
    unsigned rx_index = 0;
    if (getenv("WUPSTREAM_PUMP_TRACE")) {
        double t = now();

        if (w->pump_last > 0) {
            double gap = (t - w->pump_last) * 1000.0;

            if (gap > w->pump_gap_max)
                w->pump_gap_max = gap;

            if (gap > 5.0) w->pump_gt5++;
            if (gap > 10.0) w->pump_gt10++;
            if (gap > 20.0) w->pump_gt20++;
        }

        w->pump_last = t;
        w->pump_calls++;

        if (w->pump_calls % 500 == 0) {
            fprintf(stderr,
                "[PUMP-CADENCE] calls=%u gt5=%u gt10=%u gt20=%u max=%.3fms\n",
                w->pump_calls,
                w->pump_gt5,
                w->pump_gt10,
                w->pump_gt20,
                w->pump_gap_max);
        }
    }
    if (w->frame > 10) {                                             /* v0.5k (diagnostic): how long the socket went unread */
        double t_in = now();
        if (w->rx_drained_at > 0 && w->rx_first > 0) {
            double g = t_in - w->rx_drained_at;
            if (g > 0.002) { w->rx_gap2++; w->rx_gap_sum2 += g; }
            if (g > 0.005) w->rx_gap5++;
            if (g > w->rx_gap_max) w->rx_gap_max = g;
        }
        if (w->rx_first <= 0) w->rx_first = t_in;
        w->rx_pumps++;
    }
    uint8_t b[1100];
    struct sockaddr_in from; socklen_t fl = sizeof from;
    int n;
    while ((n = recvfrom(w->sock, (char *)b, sizeof b, 0, (struct sockaddr *)&from, &fl)) > 0) {
        rx_index++;
        if (from.sin_addr.s_addr != w->pad.sin_addr.s_addr) continue;

        /* Frozen decoder history from the GamePad. */
        if (n == 44 && memcmp(b, "TCR1", 4) == 0) {
            uint32_t v[11];
            memcpy(v, b, sizeof v);

            fprintf(stderr,
                    "[TRACE] sample=%u ms=%u rp=%u hw=%u sw=%u "
                    "ctrl=0x%X eng=0x%X eng70=0x%X "
                    "eng74=0x%X lcd84=0x%X line=0x%X\n",
                    v[1], v[2], v[3],
                    v[4] & 255u, (v[4] >> 8) & 255u,
                    v[5], v[6], v[7], v[8], v[9], v[10]);
            continue;
        }

        if (b[0] == 'N' && n >= 4 + 8 * b[1]) {
            /* WUPSTREAM_NACK_WIRE_TRACE:
               compara intervalos, no relojes absolutos. */
            if (getenv("WUPSTREAM_NACK_WIRE_TRACE") &&
                b[1] && (b[3] & 0x80u)) {
                unsigned stamp =
                    (unsigned)b[2] |
                    (((unsigned)b[3] & 0x7fu) << 8);
                double rx_time = now();
                uint32_t requested;
                memcpy(&requested, b + 4, sizeof requested);

                if (w->nack_wire_seen) {
                    unsigned pad_delta =
                        (stamp - w->nack_wire_prev_stamp)
                        & 0x7fffu;
                    double host_delta =
                        (rx_time - w->nack_wire_prev_host)
                        * 1000.0;

                    fprintf(stderr,
                        "[NACK-WIRE] host=%u requested=%u "
                        "index=%u stamp=%u "
                        "pad_delta_ms=%u host_delta_ms=%.3f "
                        "delta_diff_ms=%.3f\n",
                        w->frame, requested, rx_index,
                        stamp, pad_delta, host_delta,
                        host_delta - (double)pad_delta);
                } else {
                    fprintf(stderr,
                        "[NACK-WIRE] host=%u requested=%u "
                        "index=%u stamp=%u baseline=1\n",
                        w->frame, requested, rx_index,
                        stamp);
                }

                w->nack_wire_prev_stamp = stamp;
                w->nack_wire_prev_host = rx_time;
                w->nack_wire_seen = 1;
            }
            if (nack_pump_trace && b[1]) {
                uint32_t requested;
                memcpy(&requested, b + 4, sizeof requested);
                fprintf(stderr,
                    "[NACK-PUMP] t=%.6f host=%u requested=%u "
                    "index=%u pump_gap_ms=%.3f "
                    "inside_pump_ms=%.3f\n",
                    now(), w->frame, requested,
                    rx_index, pump_gap_ms,
                    (now() - pump_enter) * 1000.0);
            }
            if (getenv("WUPSTREAM_HELLO_NACK_TIMING") && b[1]) {
                double rx_t = now();
                uint32_t requested;
                memcpy(&requested, b + 4, sizeof requested);

                fprintf(stderr,
                    "[NACK-TIME] t=%.6f frame=%u requested=%u "
                    "entries=%u since_hello_ms=%.3f\n",
                    rx_t,
                    w->frame,
                    requested,
                    (unsigned)b[1],
                    w->last_hello > 0
                        ? (rx_t - w->last_hello) * 1000.0
                        : -1.0);
            }
            if (getenv("WUPSTREAM_NACK_TRACE") && b[1]) {
                uint32_t first_frame;
                memcpy(&first_frame, b + 4, sizeof first_frame);
                unsigned first_packet =
                    (unsigned)b[8] | ((unsigned)b[9] << 8);

                fprintf(stderr,
                    "[NACK-RX] host_frame=%u entries=%u first_frame=%u first_packet=%u age_I=%.1fms\n",
                    w->frame,
                    (unsigned)b[1],
                    first_frame,
                    first_packet,
                    w->last_in > 0 ?
                        (now() - w->last_in) * 1000.0 : -1.0);
            }
                      /* the pad lacks these packets: again, at once */
            for (int i = 0; i < b[1]; i++) {
                uint32_t f; memcpy(&f, b + 4 + 8 * i, 4);
                int k = b[8 + 8 * i] | b[9 + 8 * i] << 8, j = f % 8;
                if (getenv("WUPSTREAM_NACK_DETAIL")) {
                    int available =
                        w->kept[j].frame == f &&
                        w->kept[j].data != NULL;

                    fprintf(stderr,
                        "[NACK-DETAIL] host=%u requested=%u packet=%d available=%d cached=%u\n",
                        w->frame,
                        f,
                        k,
                        available,
                        w->kept[j].frame);
                }
                if (w->kept[j].frame != f || !w->kept[j].data) continue;
                int npk = (w->kept[j].len + 1399) / 1400;
                int age_trace =
                    getenv("WUPSTREAM_PKT_AGE_TRACE") != NULL;

                for (int q = k == 0xffff ? 0 : k;
                     q < (k == 0xffff ? npk : k + 1) && q < npk;
                     q++) {

                    double retry_at = 0.0;
                    double original_at = 0.0;

                    if (age_trace) {
                        retry_at = now();

                        if (q >= 0 && q < 256 &&
                            w->pkt_attempt_frame[j] == f)
                            original_at = w->pkt_attempt_at[j][q];
                    }

                    send_packet(w, j, q);
                    w->resent++;

                    if (age_trace) {
                        fprintf(stderr,
                            "[PKT-AGE] frame=%u packet=%d "
                            "orig_t=%.6f retx_t=%.6f "
                            "delta_ms=%.3f known=%d\n",
                            f, q,
                            original_at, retry_at,
                            original_at > 0.0 ?
                                (retry_at - original_at) * 1000.0 :
                                -1.0,
                            original_at > 0.0);
                    }
                }
            }
        }
        if (b[0] == 'M' && n > 8) for (int i = 8; i + 1 < n; i += 2) {   /* the microphone: 16-bit mono, 48 kHz */
            w->micbuf[w->mic_w] = (int16_t)(b[i] | b[i + 1] << 8); w->mic_w = (w->mic_w + 1) % 48000;
            if (w->mic_n < 48000) w->mic_n++;
        }
        if (b[0] == 'I' && n == 136) {
            /* Bit 7: fallo permanente del decodificador del GamePad.
               No intentar recuperar el hardware desde Windows. */
            if (b[1] & 0x80u) {
                if (!w->gone) {
                    fprintf(stderr,
                        "[DECODER-FAULT] El GamePad reporto un fallo "
                        "permanente del decodificador H264. "
                        "Deteniendo transmision.\n");
                    w->gone = 1;
                    if (w->started)
                        pthread_cond_broadcast(&w->cv);
                }
                continue;
            }
            double rx_time = now();
            /* Registrar intervalos con cola reportada vacia. */
            if (getenv("WUPSTREAM_QUEUE_TRACE")) {
                static int was_zero = 0;
                static double zero_since = 0.0;
                static unsigned zero_frame = 0;

                unsigned pending = (b[1] >> 1) & 7;
                int need_idr = (b[1] & 1) != 0;
                int is_zero = w->frame > 10 &&
                              !need_idr && pending == 0;

                if (is_zero && !was_zero) {
                    zero_since = rx_time;
                    zero_frame = w->frame;
                }

                if (!is_zero && was_zero) {
                    double duration =
                        (rx_time - zero_since) * 1000.0;

                    if (duration >= 10.0) {
                        fprintf(stderr,
                            "[QUEUE-ZERO] start=%u end=%u duration=%.2fms need_idr=%d pending=%u\n",
                            zero_frame, w->frame, duration,
                            need_idr, pending);
                    }
                }

                was_zero = is_zero;
            }
            if (w->last_in > 0) {
                double ms = (rx_time - w->last_in) * 1000.0;
                i_intervals++;
                i_sum_ms += ms;
                if (ms > i_max_ms) i_max_ms = ms;
                if (ms > 20.0) i_gt20++;
                if (ms > 50.0) i_gt50++;
                if (ms > 75.0) i_gt75++;
            }
            memcpy(w->report, b + 8, 128); w->have = 1; w->last_in = rx_time; w->light_pad = b[4];
            /* v0.5j (diagnostic): it came in some time after the socket was last seen empty; over 2 ms, its time here
               may be late by up to that */
            w->rx_unc = w->rx_drained_at > 0 && rx_time - w->rx_drained_at > PJ_UNC;
            refresh_seen(w, w->last_in - (b[2] | b[3] << 8) / 997300.0);   /* (ticks since its refresh: ~997.3 kHz) */
            /* Diagnostico de solicitudes IDR: solo cambios de estado. */
            {
                static int last_req = -1;
                int req = (b[1] & 1) != 0;

                if (getenv("WUPSTREAM_IDR_TRACE") && req != last_req) {
                    fprintf(stderr,
                        "[IDR-REQ] frame=%u need=%d pending=%u age_last=%.1fms\n",
                        w->frame,
                        req,
                        (unsigned)((b[1] >> 1) & 7),
                        w->last_key > 0 ?
                            (rx_time - w->last_key) * 1000.0 : -1.0);
                }

                last_req = req;

                if (req && rx_time - w->last_key > 0.1)
                    w->keyframe = 1;
            }   /* (not the requests already on their way) */
            /* the fewest frames waiting on the pad during each whole refresh (wait_prev: the last whole one, -1: none yet) */
            if (w->last_in - w->wait_t > PERIOD) {
                w->wait_over = w->wait_cur > w->ll_cushion ? w->wait_over + 1 : 0;   /* v0.6h */
                w->wait_prev = w->wait_cur; w->wait_cur = 7; w->wait_t = w->last_in;
            }
            if ((b[1] >> 1 & 7) < w->wait_cur) w->wait_cur = b[1] >> 1 & 7;
            /* v0.6b: the same kind of window for SHORT (its own: a skip does not restart it) */
            if (w->sq_t <= 0 || w->last_in - w->sq_t > PERIOD) {
                if (w->sq_t > 0) lowq_window_end(w, rx_time);
                w->sq_cur = 7; w->sq_idr = 0; w->sq_t = w->last_in;
            }
            if (b[1] & 0x81) w->sq_idr = 1;
            else if ((b[1] >> 1 & 7) < w->sq_cur) w->sq_cur = b[1] >> 1 & 7;
            ll_buffer_observe(w, rx_time, b[1]);

            if (w->ll_smart_refill) {
                unsigned flags = b[1];
                unsigned pending = (flags >> 1) & 7;

                if (w->ll_sr_report_at <= 0 ||
                    rx_time - w->ll_sr_report_at > 0.020)
                    w->ll_sr_low_reports = 0;

                w->ll_sr_report_at = rx_time;
                w->ll_sr_pending = pending;

                if (!(flags & 0x81) &&
                    pending >= 1 && pending < (unsigned)w->ll_cushion_base) {   /* v0.5h: was <= 2 */
                    if (w->ll_sr_low_reports < 2)
                        w->ll_sr_low_reports++;
                } else {
                    w->ll_sr_low_reports = 0;
                }
            }
        }
    }
    double t = now();
    w->rx_drained_at = t;                                            /* v0.5j: the socket has nothing more right now */
    static int hello_400ms = -1;
    if (hello_400ms < 0) {
        const char *setting = getenv("WUPSTREAM_HELLO_400MS");
        hello_400ms = setting &&
                      setting[0] == '1' &&
                      setting[1] == '\0';
    }
    if (t - w->last_hello > (hello_400ms ? 0.4 : 0.25)) {
        char h[32] = { 'H', 3, (char)w->mic, (char)w->light };      /* (protocol 3; byte 4, the HOME light, 0 = off) */
        memcpy(h + 8, "WUP Stream PC", 13);
        put(w, h, sizeof h);
        if (w->fill_msg_len) put(w, w->fill_msg, w->fill_msg_len);   /* v0.6d: the filler, on or off (an old pad app ignores it) */
        w->last_hello = t;

        if (getenv("WUPSTREAM_HELLO_NACK_TIMING")) {
            fprintf(stderr,
                "[HELLO-TIME] t=%.6f frame=%u period_ms=%u\n",
                t, w->frame,
                hello_400ms ? 400u : 250u);
        }
    }
    if (w->have && t - w->last_in > 2 && !w->gone) {
    fprintf(stderr,
            "[CONEXION] Timeout: %.3f segundos sin recibir paquetes I del GamePad. Frame=%u\n",
            t - w->last_in, w->frame);

    w->gone = 1;

    if (w->started)
        pthread_cond_broadcast(&w->cv);
}     /* the pad stopped answering (or left the stream) */
}

static void *sender(void *arg);
static void *encoder_worker(void *arg);

/* Called by the thread itself; Windows CPU time excludes time descheduled.
   Resolution of GetThreadTimes may be coarse for very short jobs. */
static double ll_thread_cpu_ms(void) {
#ifdef _WIN32
    FILETIME creation, exit_time, kernel, user;
    ULARGE_INTEGER k, u;
    if (!GetThreadTimes(GetCurrentThread(), &creation, &exit_time, &kernel, &user))
        return -1.0;
    k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
    u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
    return (double)(k.QuadPart + u.QuadPart) / 10000.0;
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts)) return -1.0;
    return ts.tv_sec * 1000.0 + ts.tv_nsec / 1000000.0;
#endif
}

#ifdef _WIN32
/* v0.5e scheduling boost. Opt-in: WUPSTREAM_BOOST=1 (unset or 0: identical to v0.5b). Everything newer than Windows 7 is looked up
   at run time, so no new header or link flag is needed, and an older Windows only logs a failure. */
typedef struct { ULONG Version, ControlMask, StateMask; } wup_power_throttling_state;
typedef BOOL (WINAPI *wup_set_process_information_fn)(HANDLE, int, LPVOID, DWORD);
typedef HANDLE (WINAPI *wup_av_set_char_fn)(LPCWSTR, LPDWORD);
typedef BOOL (WINAPI *wup_av_set_prio_fn)(HANDLE, int);
typedef BOOL (WINAPI *wup_query_cycles_fn)(HANDLE, PULONG64);

static int ll_boost_on(void) { const char *v = getenv("WUPSTREAM_BOOST"); return !v || !v[0] || strcmp(v, "0"); }   /* v0.6a: on unless 0 */

/* CPU cycles this thread has used (not wall time, not tick-sampled like GetThreadTimes: it has a 15.6 ms resolution).
   Wall time far above what the usual number of cycles takes means the thread was not running. 0: not available. */
static unsigned long long ll_thread_cycles(void) {
    static wup_query_cycles_fn fn; static int looked;
    if (!looked) {
        HMODULE k = GetModuleHandleA("kernel32.dll");
        fn = k ? (wup_query_cycles_fn)(void *)GetProcAddress(k, "QueryThreadCycleTime") : NULL;
        looked = 1;
    }
    ULONG64 c = 0;
    return fn && fn(GetCurrentThread(), &c) ? (unsigned long long)c : 0ULL;
}

/* Process-wide part, from wupstream_open(): high priority class, and opt out of Windows 10/11 background throttling
   (EcoQoS execution-speed throttling, and the Windows 11 rule that ignores timeBeginPeriod for a minimized or hidden program). */
static void ll_boost_process(void) {
    if (!ll_boost_on()) { fprintf(stderr, "[LL-BOOST] off (WUPSTREAM_BOOST=0)\n"); return; }
    BOOL pc = SetPriorityClass(GetCurrentProcess(), HIGH_PRIORITY_CLASS);
    DWORD pc_err = pc ? 0 : GetLastError();
    HMODULE k = GetModuleHandleA("kernel32.dll");
    wup_set_process_information_fn spi = k ? (wup_set_process_information_fn)(void *)GetProcAddress(k, "SetProcessInformation") : NULL;
    int pt_ok = 0; DWORD pt_err = 0; const char *pt_mode = "none";
    if (spi) {
        wup_power_throttling_state st = { 1, 0x1 | 0x4, 0 };       /* PROCESS_POWER_THROTTLING_CURRENT_VERSION; EXECUTION_SPEED | IGNORE_TIMER_RESOLUTION; state 0 = do not throttle */
        pt_mode = "exec+timer";
        if (!spi(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &st, sizeof st)) {
            st.ControlMask = 0x1; pt_mode = "exec-only";            /* an older Windows 10 does not know the timer bit */
            if (!spi(GetCurrentProcess(), 4, &st, sizeof st)) pt_err = GetLastError(); else pt_ok = 1;
        } else pt_ok = 1;
    } else pt_err = ERROR_PROC_NOT_FOUND;
    fprintf(stderr, "[LL-BOOST] on: process_class_high=%d(err=%lu) power_throttle_optout=%d mode=%s(err=%lu) timer_res=1ms\n",
            pc ? 1 : 0, (unsigned long)pc_err, pt_ok, pt_mode, (unsigned long)pt_err);
}

/* Thread part: highest priority and an MMCSS task (default "Pro Audio": scheduling category High; override with WUPSTREAM_MMCSS_TASK). */
static void ll_boost_thread(const char *name) {
    int ok_prio = SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST) ? 1 : 0;
    DWORD err_prio = ok_prio ? 0 : GetLastError();
    HMODULE av = LoadLibraryA("avrt.dll");
    wup_av_set_char_fn setc = av ? (wup_av_set_char_fn)(void *)GetProcAddress(av, "AvSetMmThreadCharacteristicsW") : NULL;
    wup_av_set_prio_fn setp = av ? (wup_av_set_prio_fn)(void *)GetProcAddress(av, "AvSetMmThreadPriority") : NULL;
    const char *tn = getenv("WUPSTREAM_MMCSS_TASK");
    wchar_t wtn[64]; mbstowcs(wtn, tn && tn[0] ? tn : "Pro Audio", 63); wtn[63] = 0;
    DWORD idx = 0, err_mm = 0; int ok_mm = 0, ok_mp = 0;
    if (setc) {
        HANDLE h = setc(wtn, &idx);
        if (h) { ok_mm = 1; if (setp) ok_mp = setp(h, 1 /* AVRT_PRIORITY_HIGH */) ? 1 : 0; }   /* (handle kept for the thread's life) */
        else err_mm = GetLastError();
    } else err_mm = ERROR_PROC_NOT_FOUND;
    fprintf(stderr, "[LL-BOOST] %s: thread_highest=%d(err=%lu) mmcss=%d(err=%lu,task=%s) mmcss_prio_high=%d\n",
            name, ok_prio, (unsigned long)err_prio, ok_mm, (unsigned long)err_mm, tn && tn[0] ? tn : "Pro Audio", ok_mp);
}
#endif

static void ll_priority(const char *name) {
#ifdef _WIN32
    if (ll_boost_on()) ll_boost_thread(name);
    else if (getenv("WUPSTREAM_PRIORITY")) {
        if (!SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL))
            fprintf(stderr, "[LL-PRIORITY] %s failed error=%lu\n",
                    name, (unsigned long)GetLastError());
    }
    fprintf(stderr, "[LL-PRIORITY] %s actual=%d\n", name,
            GetThreadPriority(GetCurrentThread()));
#else
    (void)name;
#endif
}

/* x264 is only called by this worker after initialization. Its output
   NALs remain valid until the next encode; sender consumes them first. */
static void *encoder_worker(void *arg) {
    wupstream *w = arg;
    ll_priority("encoder");
    pthread_mutex_lock(&w->mu);
    for (;;) {
        while (!w->enc_pending && !w->quit)
            pthread_cond_wait(&w->cv, &w->mu);
        if (!w->enc_pending && w->quit) break;
        w->enc_pending = 0;
        double submitted = w->enc_submit_at;
        pthread_mutex_unlock(&w->mu);

        x264_nal_t *nal = NULL;
        int nn = 0;
        x264_picture_t out;
#ifdef _WIN32
        unsigned long long cyc0 = ll_thread_cycles();
#endif
        double start = now(), cpu0 = ll_thread_cpu_ms();
        int rc = x264_encoder_encode(w->enc, &nal, &nn, &w->enc_pic, &out);
        double cpu1 = ll_thread_cpu_ms(), finish = now();
#ifdef _WIN32
        unsigned long long cyc1 = ll_thread_cycles();
        double cyc_m = cyc0 && cyc1 >= cyc0 ? (double)(cyc1 - cyc0) / 1e6 : -1.0;
#else
        double cyc_m = -1.0;
#endif

        pthread_mutex_lock(&w->mu);
        w->enc_result = rc;
        w->enc_nal = nal;
        w->enc_nn = nn;
        w->enc_wall_ms = (finish - start) * 1000.0;
        w->enc_cpu_ms = cpu0 >= 0 && cpu1 >= cpu0 ? cpu1 - cpu0 : -1.0;
        w->enc_cyc_m = cyc_m;
        w->enc_dispatch_ms = (start - submitted) * 1000.0;
        w->ll_enc_finish_at = finish;
        w->enc_done = 1;
        pthread_cond_broadcast(&w->cv);
    }
    pthread_mutex_unlock(&w->mu);
    return NULL;
}

/* Wait briefly for the encoder, waking immediately on completion.
   Release mu while asleep, so the host can prepare its next picture. */
static void ll_wait_encoder(wupstream *w) {
    struct timespec deadline;
    if (timespec_get(&deadline, TIME_UTC) == TIME_UTC) {
        deadline.tv_nsec += 1000000;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec++;
            deadline.tv_nsec -= 1000000000L;
        }
        pthread_cond_timedwait(&w->cv, &w->mu, &deadline);
    } else {
        pthread_mutex_unlock(&w->mu);
        nap();
        pthread_mutex_lock(&w->mu);
    }
}

wupstream *wupstream_open(const char *ip, int timeout_ms) {
#ifdef _WIN32
    WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd); timeBeginPeriod(1); ll_boost_process();
#endif
    wupstream *w = calloc(1, sizeof *w);
    if (!w) return 0;
    w->sock = (int)socket(AF_INET, SOCK_DGRAM, 0);                   /* (its own port: several GamePads, several programs) */
    struct sockaddr_in me = { 0 };
    me.sin_family = AF_INET;
    if (bind(w->sock, (struct sockaddr *)&me, sizeof me)) { closesocket(w->sock); free(w); return 0; }
#ifdef _WIN32
    u_long nb = 1; ioctlsocket(w->sock, FIONBIO, &nb);
#else
    fcntl(w->sock, F_SETFL, fcntl(w->sock, F_GETFL) | O_NONBLOCK);
#endif
    /* v0.5i: the send buffer (WUPSTREAM_SNDBUF_KB). v0.6a: 128 KB unless set; 0 leaves the system's. */
    int sndbuf_def = -1, sndbuf_now = -1;
    { socklen_t sl = sizeof sndbuf_def;
      if (getsockopt(w->sock, SOL_SOCKET, SO_SNDBUF, (char *)&sndbuf_def, &sl)) sndbuf_def = -1; }
    const char *sndbuf = getenv("WUPSTREAM_SNDBUF_KB");
    long sndbuf_kb = 128;
    if (sndbuf) {
        char *e;
        sndbuf_kb = strtol(sndbuf, &e, 10);
        if (e == sndbuf || *e || (sndbuf_kb && (sndbuf_kb < 64 || sndbuf_kb > 4096))) {
            fprintf(stderr, "[LL-ERROR] SNDBUF_KB must be 0 (the system's) or between 64 and 4096\n");
            closesocket(w->sock); free(w); return 0;
        }
    }
    if (sndbuf_kb) {
        long kb = sndbuf_kb;
        int v = (int)kb * 1024;
        if (setsockopt(w->sock, SOL_SOCKET, SO_SNDBUF, (const char *)&v, sizeof v)) {
            fprintf(stderr, "[LL-ERROR] setsockopt(SO_SNDBUF, %d) failed\n", v);
            closesocket(w->sock); free(w); return 0;
        }
        socklen_t sl = sizeof sndbuf_now;
        if (getsockopt(w->sock, SOL_SOCKET, SO_SNDBUF, (char *)&sndbuf_now, &sl)) sndbuf_now = -1;
    }
    w->pad.sin_family = AF_INET; w->pad.sin_port = htons(50000);
    if (!pad_fill_setup(w)) { closesocket(w->sock); free(w); return 0; }   /* v0.6d: before the first hello */
    double end = now() + timeout_ms / 1000.0;
    if (ip) w->pad.sin_addr.s_addr = inet_addr(ip);
    else {                                                           /* the first GamePad that announces itself ('B', to port 50001) */
        int find = (int)socket(AF_INET, SOCK_DGRAM, 0), one = 1;
        setsockopt(find, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
#ifdef SO_REUSEPORT
        setsockopt(find, SOL_SOCKET, SO_REUSEPORT, (const char *)&one, sizeof one);   /* (other programs looking too) */
#endif
        me.sin_port = htons(50001);
#ifdef _WIN32
        ioctlsocket(find, FIONBIO, &nb);
#else
        fcntl(find, F_SETFL, fcntl(find, F_GETFL) | O_NONBLOCK);
#endif
        int ok = !bind(find, (struct sockaddr *)&me, sizeof me);
        while (ok && !w->pad.sin_addr.s_addr) {
            uint8_t b[16]; struct sockaddr_in from; socklen_t fl = sizeof from;
            if (recvfrom(find, (char *)b, sizeof b, 0, (struct sockaddr *)&from, &fl) >= 1 && b[0] == 'B') w->pad.sin_addr = from.sin_addr;
            else if (now() > end) ok = 0;
            else nap();
        }
        closesocket(find);
        if (!ok) { wupstream_close(w); return 0; }
    }
    while (!w->have || !w->locked) {                                 /* hello until it answers, and we know where its screen's refresh is */
        pump(w);
        if (w->gone || now() > end) { wupstream_close(w); return 0; }
        nap();
    }
    x264_param_t p;
    x264_param_default_preset(&p, "veryfast", "zerolatency");
    static const char *drc[][2] = { { "drh-mode", "1" }, { "ref", "1" }, { "bframes", "0" }, { "cabac", "1" },
        { "constrained-intra", "1" }, { "intra-refresh", "0" }, { "weightp", "0" }, { "8x8dct", "0" },
        { "chroma-qp-offset", "0" }, { "mvrange", "64" }, { "partitions", "i4x4" }, { "scenecut", "0" },
        { "keyint", "infinite" }, { "slices", "1" }, { "sliced-threads", "0" }, { "threads", "1" }, { "aud", "0" },
        { "ipratio", "1.0" } };
    for (unsigned i = 0; i < sizeof drc / sizeof *drc; i++) x264_param_parse(&p, drc[i][0], drc[i][1]);
    /* constant quality (CRF), capped at 10 Mbps: above that frames get lost over the pad's Wi-Fi and its decoder falls
       behind (measured); a busy frame may borrow 3 frames' worth */
    int kbps = getenv("WUPSTREAM_KBPS") ? atoi(getenv("WUPSTREAM_KBPS")) : 10000;
    p.i_width = WUPSTREAM_W; p.i_height = WUPSTREAM_H; p.i_csp = X264_CSP_I420; p.i_fps_num = 60; p.i_fps_den = 1;
    p.rc.i_rc_method = X264_RC_CRF; p.rc.f_rf_constant = getenv("WUPSTREAM_CRF") ? (float)atof(getenv("WUPSTREAM_CRF")) : 18;
    p.rc.i_vbv_max_bitrate = kbps; p.rc.i_vbv_buffer_size = kbps / 60;
    p.i_log_level = getenv("WUPSTREAM_DEBUG") ? X264_LOG_INFO : X264_LOG_ERROR;
    if (getenv("WUPSTREAM_X264")) {                                  /* more x264 settings, "key=value:key=value" */
        char b[512]; snprintf(b, sizeof b, "%s", getenv("WUPSTREAM_X264"));
        for (char *t = strtok(b, ":"); t; t = strtok(NULL, ":")) { char *v = strchr(t, '='); if (v) *v++ = 0; x264_param_parse(&p, t, v ? v : "1"); }
    }
    x264_param_apply_profile(&p, "high");
    if (!(w->enc = x264_encoder_open(&p))) { wupstream_close(w); return 0; }
    x264_encoder_parameters(w->enc, &p);
    if (p.i_threads != 1 || p.i_bframe != 0 ||
        p.b_sliced_threads || p.i_slice_count != 1) {
        fprintf(stderr, "[LL-ERROR] require single thread, one slice, no B frames\n");
        wupstream_close(w); return 0;
    }
    if (x264_picture_alloc(&w->pic, X264_CSP_I420, WUPSTREAM_W, WUPSTREAM_H)) {
        wupstream_close(w); return 0;
    }
    w->pic_ready = 1;
    if (x264_picture_alloc(&w->enc_pic, X264_CSP_I420, WUPSTREAM_W, WUPSTREAM_H)) {
        wupstream_close(w); return 0;
    }
    w->enc_pic_ready = 1;
    w->slices = malloc(WUPSTREAM_W * WUPSTREAM_H * 2);
    if (!w->slices) { wupstream_close(w); return 0; }
    if (getenv("WUPSTREAM_DUMP")) w->dump = fopen(getenv("WUPSTREAM_DUMP"), "wb");
    w->ll_lead = 0.010;                                              /* v0.6a: was 5 ms */
    const char *lead = getenv("WUPSTREAM_LL_LEAD_MS");
    if (lead) {
        char *end;
        double ms = strtod(lead, &end);
        if (end == lead || *end || !isfinite(ms) || ms < 4.0 || ms > 12.0) {
            fprintf(stderr, "[LL-ERROR] LEAD_MS must be between 4 and 12\n");
            wupstream_close(w); return 0;
        }
        w->ll_lead = ms / 1000.0;
    }
    {   /* v0.6f: the program's picture just in time (v0.6g: on unless WUPSTREAM_PIC_JIT=0) */
        const char *s = getenv("WUPSTREAM_PIC_JIT");
        w->pic_jit = !(s && s[0]) || atoi(s) > 0;
        w->pic_jit_s = 0.004;
        if ((s = getenv("WUPSTREAM_PIC_JIT_MS")) && s[0]) {
            char *e;
            double ms = strtod(s, &e);
            if (e == s || *e || !isfinite(ms) || ms < 1.0 || ms > 8.0) {
                fprintf(stderr, "[LL-ERROR] PIC_JIT_MS must be between 1 and 8 (default 4)\n");
                wupstream_close(w); return 0;
            }
            w->pic_jit_s = ms / 1000.0;
        }
        if (w->pic_jit) {
            if (x264_picture_alloc(&w->pic_back, X264_CSP_I420, WUPSTREAM_W, WUPSTREAM_H)) {
                wupstream_close(w); return 0;
            }
            w->pic_back_ready = 1;
        }
    }
    const char *overlap = getenv("WUPSTREAM_LL_OVERLAP");
    w->ll_overlap_enabled = overlap ? !strcmp(overlap, "1")         /* v0.6a: on unless 0, or with the legacy REFILL */
                                    : !getenv("WUPSTREAM_REFILL");
    /* Refill can insert an extra frame; do not speculate across it. */
    if (w->ll_overlap_enabled && getenv("WUPSTREAM_REFILL")) {
        fprintf(stderr, "[LL-ERROR] OVERLAP and REFILL cannot be combined\n");
        wupstream_close(w); return 0;
    }
    const char *ll_adaptive_setting =
        getenv("WUPSTREAM_LL_ADAPTIVE");

    w->ll_adaptive = ll_adaptive_setting &&
        !strcmp(ll_adaptive_setting, "1");

    w->ll_cushion = w->ll_adaptive ? 3 : 2;                          /* v0.6a: 2 (was 3); the adaptive buffer keeps 3 */

    /* v0.5h: the cushion. The adaptive buffer (LL v0.4a) switches between 3 and 4 by itself: not with this. */
    const char *cushion = getenv("WUPSTREAM_LL_CUSHION");
    if (cushion) {
        char *end;
        long c = strtol(cushion, &end, 10);
        if (end == cushion || *end || c < 1 || c > 4) {                /* v0.6h: 1 too */
            fprintf(stderr, "[LL-ERROR] LL_CUSHION must be 1, 2, 3 or 4\n");
            wupstream_close(w); return 0;
        }
        if (w->ll_adaptive) {
            fprintf(stderr, "[LL-ERROR] LL_CUSHION and LL_ADAPTIVE cannot be combined\n");
            wupstream_close(w); return 0;
        }
        w->ll_cushion = (int)c;
    }
    w->ll_cushion_base = w->ll_cushion;
    {   /* v0.6h: how many report windows in a row must show more than the cushion waiting before a refresh is skipped.
           2 = as before. At cushion 1 the one-frame moment of each refresh is short (from the take to our next frame),
           so a window can miss it and look like an extra frame: the default there is 3. */
        const char *s = getenv("WUPSTREAM_LL_SKIP_WINDOWS");
        w->skip_windows = w->ll_cushion_base == 1 ? 3 : 2;
        if (s && s[0]) {
            char *end;
            long n = strtol(s, &end, 10);
            if (end == s || *end || n < 2 || n > 6) {
                fprintf(stderr, "[LL-ERROR] LL_SKIP_WINDOWS must be between 2 and 6 (default 2; 3 with LL_CUSHION=1)\n");
                wupstream_close(w); return 0;
            }
            w->skip_windows = (int)n;
        }
    }

    const char *smart_refill =
        getenv("WUPSTREAM_LL_SMART_REFILL");

    w->ll_smart_refill = smart_refill ? !strcmp(smart_refill, "1")  /* v0.6a: on unless 0, or when it cannot be */
                                      : w->ll_overlap_enabled && !w->ll_adaptive && !getenv("WUPSTREAM_REFILL");

    if (w->ll_smart_refill &&
        (!w->ll_overlap_enabled ||
         w->ll_adaptive ||
         getenv("WUPSTREAM_REFILL"))) {

        fprintf(stderr,
            "[LL-ERROR] Smart Refill requires OVERLAP=1, "
            "ADAPTIVE=0 and legacy REFILL disabled\n");

        wupstream_close(w);
        return 0;
    }

    if (w->ll_cushion_base > 1)
        fprintf(stderr,
            "[LL-REFILL-INIT] enabled=%d "
            "pending=1-%d reports=2 cooldown_ms=500 "
            "margin_ms=8 wait_ms=2\n",
            w->ll_smart_refill, w->ll_cushion_base - 1);
    else                                                             /* v0.6h: the reports rule has no range at 1 */
        fprintf(stderr,
            "[LL-REFILL-INIT] enabled=%d "
            "pending=none (cushion 1: reports rule off) reports=2 cooldown_ms=500 "
            "margin_ms=8 wait_ms=2\n",
            w->ll_smart_refill);

    fprintf(stderr,
        "[LL-BUFFER-INIT] enabled=%d cushion=%d "
        "low=3 stable_ms=5000\n",
        w->ll_adaptive, w->ll_cushion);

    w->keyframe = 1;
    w->drop = getenv("WUPSTREAM_DROP") ? atoi(getenv("WUPSTREAM_DROP")) : 0;
    w->phase = (getenv("WUPSTREAM_PHASE_MS") ? atof(getenv("WUPSTREAM_PHASE_MS")) : 3) / 1000;
    for (int i = 0; i < 4; i++) {                                    /* the sticks at rest (each pad is a little off) */
        int v = (w->report[6 + 2 * i] | w->report[7 + 2 * i] << 8) - 0x800;
        w->center[i] = v > -300 && v < 300 ? v : 0;
    }
    if (pthread_mutex_init(&w->mu, NULL)) { wupstream_close(w); return 0; }
    if (pthread_cond_init(&w->cv, NULL)) {
        pthread_mutex_destroy(&w->mu);
        wupstream_close(w); return 0;
    }
    w->sync_ready = 1;
    w->enc_started = !pthread_create(&w->enc_thread, NULL, encoder_worker, w);
    if (!w->enc_started) { wupstream_close(w); return 0; }
    /* Publish started under mu before sender can enter its loop. */
    pthread_mutex_lock(&w->mu);
    w->started = !pthread_create(&w->thread, NULL, sender, w);
    pthread_mutex_unlock(&w->mu);
    if (!w->started) { wupstream_close(w); return 0; }
    fprintf(stderr, "[LL-PIPELINE] v0.6h (v0.6g + WUPSTREAM_LL_CUSHION=1 accepted) Fixed Low Latency encoder worker; lead=%.1fms overlap=%d\n",
            w->ll_lead * 1000.0, w->ll_overlap_enabled);
    {   /* v0.6a: every setting that now has a tested default, its value, and which ones were set by hand */
        static const char *const k[] = { "WUPSTREAM_PHASE_FIX", "WUPSTREAM_PUMP_SEND", "WUPSTREAM_BOOST",
                                          "WUPSTREAM_LL_CUSHION", "WUPSTREAM_SNDBUF_KB", "WUPSTREAM_LL_OVERLAP",
                                          "WUPSTREAM_LL_SMART_REFILL", "WUPSTREAM_LL_LEAD_MS",
                                          "WUPSTREAM_SR_SHORT", "WUPSTREAM_TEST_GAP_S",     /* (v0.6b) */
                                          "WUPSTREAM_PAD_FILL", "WUPSTREAM_PAD_FILL_LINES", "WUPSTREAM_PAD_FILL_MAX",
                                          "WUPSTREAM_PAD_FILL_WAIT_MS",                     /* (v0.6d) */
                                          "WUPSTREAM_PIC_JIT", "WUPSTREAM_PIC_JIT_MS",      /* (v0.6f) */
                                          "WUPSTREAM_LL_SKIP_WINDOWS" };                    /* (v0.6h) */
        char hand[512] = "";
        size_t n = 0;
        for (unsigned i = 0; i < sizeof k / sizeof *k; i++) {
            const char *v = getenv(k[i]);
            if (v && n < sizeof hand) n += (size_t)snprintf(hand + n, sizeof hand - n, " %s=%s", k[i] + 10, v);
        }
        int boost = 0;
#ifdef _WIN32
        boost = ll_boost_on();
#endif
        fprintf(stderr, "[LL-CONFIG] v0.6h phase_fix=%d pump_send=%d boost=%d cushion=%d sndbuf_kb=%ld overlap=%d "
                "smart_refill=%d sr_short=%d lead_ms=%.1f pad_fill=%d pic_jit=%d skip_windows=%d; set by hand:%s\n",
                phase_fix(), pump_send(), boost,
                w->ll_cushion_base, sndbuf_kb, w->ll_overlap_enabled, w->ll_smart_refill, sr_short(), w->ll_lead * 1000.0,
                w->fill_on, w->pic_jit, w->skip_windows, n ? hand : " none (all defaults)");
    }
    if (w->pic_jit)                                                  /* v0.6f (v0.6g: says whether by default) */
        fprintf(stderr, "[LL-PIC-JIT] on: the program's picture is asked for %.1f ms before the encoder takes it "
                "(%s; %s); off by itself if it is late in %d+ of %d frames, %d times in a row\n", w->pic_jit_s * 1000.0,
                getenv("WUPSTREAM_PIC_JIT") && getenv("WUPSTREAM_PIC_JIT")[0] ? "WUPSTREAM_PIC_JIT" : "default",
                getenv("WUPSTREAM_PIC_JIT_MS") && getenv("WUPSTREAM_PIC_JIT_MS")[0] ? "WUPSTREAM_PIC_JIT_MS" : "default 4 ms",
                PIC_AUTO_LATE, PIC_AUTO_WIN, PIC_AUTO_WINS);
    else
        fprintf(stderr, "[LL-PIC-JIT] off (WUPSTREAM_PIC_JIT=0): wupstream_frame() returns as soon as the encoder took "
                "the picture, as v0.6e\n");
    fprintf(stderr, "[LL-CUSHION] %d frame%s waiting on the pad (%s)%s; a refresh is skipped after %d windows above it "
            "(%s)\n", w->ll_cushion_base,
            w->ll_cushion_base == 1 ? "" : "s",
            getenv("WUPSTREAM_LL_CUSHION") ? "WUPSTREAM_LL_CUSHION" : w->ll_adaptive ? "default with LL_ADAPTIVE" : "default",
            w->ll_cushion_base == 1 ? "; v0.6h: Smart Refill by the short rule only, a late frame is covered by the "
                                      "pad's empty frame (LCD Filler app)" : "",
            w->skip_windows,
            getenv("WUPSTREAM_LL_SKIP_WINDOWS") && getenv("WUPSTREAM_LL_SKIP_WINDOWS")[0] ? "WUPSTREAM_LL_SKIP_WINDOWS"
            : w->ll_cushion_base == 1 ? "default with cushion 1" : "default");
    if (sndbuf_kb)                                                   /* (-1: the system did not say) */
        fprintf(stderr, "[LL-SNDBUF] send buffer %d bytes (%s%ld KB; system default %d bytes)\n",
                sndbuf_now, sndbuf ? "WUPSTREAM_SNDBUF_KB=" : "default ", sndbuf_kb, sndbuf_def);
    else
        fprintf(stderr, "[LL-SNDBUF] send buffer %d bytes (system default, WUPSTREAM_SNDBUF_KB=0)\n", sndbuf_def);
    fprintf(stderr, "[LL-PHASE] %s (%s)\n", phase_fix() >= 3 ? "v0.5j tracker: v0.5g, no late re-acquisition while >=4"
                                                               " readings sit at our phase, nor twice in 120 s"
                                     : phase_fix() >= 2 ? "v0.5g tracker, holds through noise"
                                     : phase_fix() ? "v0.5f tracker"
                                     : "original tracker",
            getenv("WUPSTREAM_PHASE_FIX") && getenv("WUPSTREAM_PHASE_FIX")[0] ? "WUPSTREAM_PHASE_FIX" : "default");
    if (phase_fix() >= 2) fprintf(stderr, "[LL-PHASE] dense=%d of 64 within %.0f ms\n", phase_dense_min(), PG_DENSE_W * 1000.0);
    fprintf(stderr, "[LL-PUMP-SEND] %s\n", pump_send()
            ? "on: reads the pad while waiting for the send slot and between packets"
            : "off: no reads from slot - lead to the end of the spread, as v0.5j (WUPSTREAM_PUMP_SEND=0)");
    {   /* v0.6c: on by default */
        const char *v = getenv("WUPSTREAM_SR_SHORT");
        const char *by = v && v[0] ? "WUPSTREAM_SR_SHORT" : "default";
        if (!sr_short())
            fprintf(stderr, "[LL-SR-SHORT] off: Smart Refill by reports only, as v0.6a (WUPSTREAM_SR_SHORT=0)\n");
        else if (!w->ll_smart_refill)
            fprintf(stderr, "[LL-SR-SHORT] %d, but Smart Refill is off: nothing refills (%s)\n", sr_short(), by);
        else if (sr_short() == 1)
            fprintf(stderr, "[LL-SR-SHORT] 1: Smart Refill also refills a queue short through 3 whole windows, "
                    "as v0.6b (%s)\n", by);
        else
            fprintf(stderr, "[LL-SR-SHORT] 2: Smart Refill also refills a queue short through 3 whole windows while "
                    "the latest report is below the cushion (%s)\n", by);
    }
    if (test_gap_s() > 0)
        fprintf(stderr, "[TEST-GAP] on: 2 refreshes without a frame every %g s (WUPSTREAM_TEST_GAP_S): a test, not for play\n",
                test_gap_s());
    {   /* v0.6d; v0.6e: on by default */
        const uint8_t *m = w->fill_msg;
        int lo = m[6] | m[7] << 8, hi = m[8] | m[9] << 8, wait = m[4] | m[5] << 8;
        const char *v = getenv("WUPSTREAM_PAD_FILL");
        const char *by = v && v[0] ? "WUPSTREAM_PAD_FILL" : "default";
        char most[32] = "no limit in a row";
        if (m[10]) snprintf(most, sizeof most, "at most %d in a row", m[10]);
        if (w->fill_on)
            fprintf(stderr, "[LL-PAD-FILL] on: the pad puts an empty frame (%d bytes) in when its decoder's queue is empty at "
                    "lines %d-%d, %s, %d ms after the last real frame at the earliest (%s; "
                    "needs the pad app LCD Filler: its log says [FILL-CONFIG])\n",
                    m[3], lo, hi, most, wait, by);
        else if (w->fill_why)
            fprintf(stderr, "[LL-PAD-FILL] off: %s\n", w->fill_why);
        else
            fprintf(stderr, "[LL-PAD-FILL] off (WUPSTREAM_PAD_FILL=0)\n");
    }
    return w;
}

int wupstream_input(wupstream *w, wupstream_input_t *in) {
    uint8_t snapshot[128];
    int gone, light_pad;
    pthread_mutex_lock(&w->mu);
    pump(w);
    memcpy(snapshot, w->report, sizeof snapshot);
    gone = w->gone; light_pad = w->light_pad;
    pthread_mutex_unlock(&w->mu);
    const uint8_t *r = snapshot;
    memset(in, 0, sizeof *in);
    memcpy(in->report, r, 128);
    in->buttons = (r[2] << 8 | r[3]) & ~1u;                          /* (bit 0 is SYNC: the pad's, not ours) */
    if (r[0x50] & 0x80) in->buttons |= WUPSTREAM_L3;
    if (r[0x50] & 0x40) in->buttons |= WUPSTREAM_R3;
    if (r[0x50] & 0x20) in->buttons |= WUPSTREAM_TV;
    int *st[4] = { &in->lx, &in->ly, &in->rx, &in->ry };
    for (int i = 0; i < 4; i++) *st[i] = (r[6 + 2 * i] | r[7 + 2 * i] << 8) - 0x800 - w->center[i];
    for (int i = 0; i < 3; i++) {
        in->accel[i] = (int16_t)(r[15 + 2 * i] | r[16 + 2 * i] << 8);
        in->gyro[i] = (int32_t)((uint32_t)(r[21 + 3 * i] | r[22 + 3 * i] << 8 | r[23 + 3 * i] << 16) << 8) >> 8;
    }
    in->volume = r[14];
    in->backlight = light_pad;
    /* The battery: the report's byte 5 is the pad's own continuous reading, byte 4 its power flags (bit 0: plugged in, bit
       6: charging); the console draws its battery symbol from these (the pad's firmware only passes them on). The scale is
       from the thresholds in the pad's power controller firmware (UMI_ section: 9 sets of 5, the lowest steps at 136-141,
       the highest at 147-158); a full battery read 166 on the pad, and 12 more while charging. */
    int raw = r[5] - (r[4] & 0x40 ? 12 : 0);
    in->battery = !r[5] ? -1 : raw <= 136 ? 0 : raw >= 158 ? 100 : (raw - 136) * 100 / 22;
    in->charging = r[4] >> 6 & 1; in->plugged = r[4] & 1;
    int n = 0, sx = 0, sy = 0;                                       /* ten touch samples: x, y (bit 15 = valid) */
    for (int i = 0; i < 10; i++) {
        int x = r[36 + 4 * i] | r[37 + 4 * i] << 8, y = r[38 + 4 * i] | r[39 + 4 * i] << 8;
        if (x & y & 0x8000) { sx += x & 0xfff; sy += y & 0xfff; n++; }
    }
    if (n) {                                                         /* (calibration measured on the pad) */
        int x = (sx / n - 107) * WUPSTREAM_W / (3980 - 107), y = (3895 - sy / n) * WUPSTREAM_H / (3895 - 155);
        in->touched = 1; in->tx = x < 0 ? 0 : x >= WUPSTREAM_W ? WUPSTREAM_W - 1 : x; in->ty = y < 0 ? 0 : y >= WUPSTREAM_H ? WUPSTREAM_H - 1 : y;
    }
    return gone ? -1 : 0;
}

/* encode the picture in w->pic and send it: at the next refresh slot, or at once (the cushion's repeats) */
static double tx_prev, tx_max_gap_ms;
static unsigned tx_gaps20, tx_gaps30, tx_gaps50;
static unsigned diag_plan30, diag_skip30, diag_late5;
static unsigned diag_enc10, diag_burst30;
static unsigned tx_regular, tx_burst;
static unsigned tx_enc5, tx_enc10;
static unsigned tx_late2, tx_late5, tx_late10;
static double tx_enc_max, tx_late_max;

/* mu held; previous result must already have been consumed. */
static void ll_submit_picture(wupstream *w, uint32_t frame, int key, int at_once) {
    /* One private encoder image; producer can fill w->pic while it runs.
       Never overwrite enc_pic until encoder has finished. */
    for (int plane = 0; plane < 3; plane++) {
        int rows = plane ? WUPSTREAM_H / 2 : WUPSTREAM_H;
        int cols = plane ? WUPSTREAM_W / 2 : WUPSTREAM_W;
        for (int row = 0; row < rows; row++)
            memcpy(w->enc_pic.img.plane[plane] + row * w->enc_pic.img.i_stride[plane],
                   w->pic.img.plane[plane] + row * w->pic.img.i_stride[plane], cols);
    }
    w->enc_pic.i_type = key ? X264_TYPE_IDR : X264_TYPE_AUTO;
    w->enc_pic.i_pts = frame;
    double taken = now();                                           /* v0.6f */
    if (w->fresh) {
        w->fresh = 0; w->sent++;
        w->enc_pic_at = w->pic_at;
        pic_add(&w->ps_wait, (taken - w->pic_at) * 1000.0);
    } else {
        if (!at_once) w->repeats++;
        w->enc_pic_at = 0;
    }

    w->enc_done = 0;
    w->enc_pending = 1;
    w->enc_submit_at = now();
    pthread_cond_broadcast(&w->cv);

}

/* v0.6f (WUPSTREAM_PIC_JIT): ask the program for its next picture, unless one is waiting or already asked for. mu held. */
static void pic_ask(wupstream *w, double t) {
    if (!w->pic_jit || w->fresh || w->pic_asked) return;
    w->pic_asked = w->pic_want = 1;
    w->pic_want_at = t;
    w->pic_asks++;
    pthread_cond_broadcast(&w->cv);
}

/* v0.6f: a frame encoded on its own (no prefetch) takes the picture at slot - LEAD; with PIC_JIT, give the program up to
   PIC_JIT_MS to hand it over (it was asked that long before; if it is late, it is asked now). mu held. */
static void pic_take_wait(wupstream *w) {
    if (w->fresh) return;
    pic_ask(w, now());
    double until = now() + w->pic_jit_s;
    int waited = 0;
    while (!w->fresh && !w->quit && !w->gone && now() < until) {
        pump(w);
        pthread_mutex_unlock(&w->mu);
        nap();
        pthread_mutex_lock(&w->mu);
        waited = 1;
    }
    if (w->fresh) { if (waited) w->pic_take_waited++; }
    else w->pic_take_late++;
}

/* v0.6f: the picture's way, in ms (avg p50 p90 max): handed over -> taken by the encoder, taken -> its frame's first packet,
   handed over -> first packet (its age on the wire); the conversion; with PIC_JIT, asked -> handed over */
static void pic_report(wupstream *w, const char *tag) {
    const pic_stat *s[5] = { &w->ps_wait, &w->ps_hold, &w->ps_age, &w->ps_conv, &w->ps_answer };
    double a[5];
    for (int i = 0; i < 5; i++) a[i] = s[i]->n ? s[i]->sum / s[i]->n : 0.0;
    fprintf(stderr, "[%s] jit=%d ask_ms=%.1f frames=%u new=%u | wait avg=%.2f p50=%.1f p90=%.1f max=%.2f"
            " | hold avg=%.2f p50=%.1f p90=%.1f max=%.2f | age avg=%.2f p50=%.1f p90=%.1f max=%.2f"
            " | conv avg=%.2f max=%.2f | asked=%u answer avg=%.2f p90=%.1f max=%.2f late_prefetch=%u take_waited=%u take_late=%u auto_off=%d\n",
            tag, w->pic_jit, w->pic_jit_s * 1000.0, w->pic_frames, w->pic_new,
            a[0], pic_pct(s[0], 0.5), pic_pct(s[0], 0.9), s[0]->max,
            a[1], pic_pct(s[1], 0.5), pic_pct(s[1], 0.9), s[1]->max,
            a[2], pic_pct(s[2], 0.5), pic_pct(s[2], 0.9), s[2]->max,
            a[3], s[3]->max,
            w->pic_asks, a[4], pic_pct(s[4], 0.9), s[4]->max,
            w->pic_late_prefetch, w->pic_take_waited, w->pic_take_late, w->pic_auto_off);   /* (v0.6g: auto_off) */
}

/* Only speculate one new raw picture during a regular P-frame send.
   The current NAL has already been copied into kept[]. Never drop or
   reorder an encoded picture. IDR and refill bursts stay serialized. */
static void ll_try_overlap(wupstream *w, int at_once, int idr, double t0) {
    if (!w->ll_overlap_enabled || at_once || idr || w->extra ||
        w->quit || w->gone || w->keyframe || !w->fresh ||
        w->ll_prefetched || !w->enc_done ||
        w->wait_cur > w->ll_cushion_base + 1 || w->wait_prev > w->ll_cushion_base + 1)   /* v0.5h: was CUSHION (4) */
        return;
    /* Stale reports or late transmissions are poor prefetch candidates. */
    double t = now();
    if (t - w->last_in > 0.030 || t - t0 > 0.004 ||
        t0 - w->next > 0.004) return;
    w->ll_prefetched = 1;
    w->ll_prefetch_frame = w->frame + 1;
    w->ll_prev_tx_start = t0;
    w->ll_prefetch_submitted++;
    ll_submit_picture(w, w->ll_prefetch_frame, 0, 0);
}

static void ll_manual_idr_log(const char *event,
                              uint32_t frame, int idr) {
#ifdef _WIN32
    SYSTEMTIME st;
    GetLocalTime(&st);

    fprintf(stderr,
        "[MANUAL-IDR-%s] %04u-%02u-%02uT%02u:%02u:%02u.%03u "
        "frame=%u idr=%d\n",
        event,
        (unsigned)st.wYear,
        (unsigned)st.wMonth,
        (unsigned)st.wDay,
        (unsigned)st.wHour,
        (unsigned)st.wMinute,
        (unsigned)st.wSecond,
        (unsigned)st.wMilliseconds,
        frame, idr);
#else
    (void)event;
    (void)frame;
    (void)idr;
#endif
}

static void send_picture(wupstream *w, int at_once) {
    if (at_once == 2 &&
        (!w->ll_prefetched ||
         !w->enc_done ||
         w->ll_prefetch_frame != w->frame))
        return;

    /* one frame per refresh of the pad's screen, sent from a fixed point of it */
    double t2 = now();
    int slot_skip = 0;
    if (at_once) w->next = t2;
    else {
        double k = ceil((t2 + 0.004 - w->vbase - w->phase) / w->vper), slot = w->vbase + w->phase + k * w->vper;
        if (slot - w->next < w->vper * 0.5) slot += w->vper;         /* (never two in one refresh) */
        if (test_gap_s() > 0 && w->frame > 600) {                    /* v0.6b test: no frame for 2 refreshes */
            if (w->tg_last <= 0) w->tg_last = t2;
            else if (t2 - w->tg_last >= test_gap_s()) {
                w->tg_last = t2; w->tg_count++;
                slot += 2 * w->vper;
                fprintf(stderr, "[TEST-GAP] frame=%u n=%d: 2 refreshes without a frame (WUPSTREAM_TEST_GAP_S=%g)\n",
                        w->frame, w->tg_count, test_gap_s());
            }
        }
        /* The pad's decoder starts at most one frame per refresh, so it never catches up by itself: when more than the
           cushion waited there through a whole refresh (a big frame took longer than one to decode), let a refresh pass.
           Never on older readings: that empties its queue. */
        if (!getenv("WUPSTREAM_NO_SKIP") &&
            w->wait_over >= w->skip_windows - 1 &&                   /* v0.6h: SKIP_WINDOWS-1 whole ones (2: as before) */
            w->wait_prev > w->ll_cushion &&
            w->wait_cur > w->ll_cushion &&
            (!w->ll_adaptive ||
             (w->last_in > 0 &&
              t2 - w->last_in <= 0.030))) {
            if (getenv("WUPSTREAM_TIMING_DIAG"))
                fprintf(stderr,
                        "[TX-SKIP] frame=%u wait_prev=%d wait_cur=%d age_I=%.1fms\n",
                        w->frame, w->wait_prev, w->wait_cur,
                        (now() - w->last_in) * 1000.0);
            slot += w->vper;
            slot_skip = 1;
            w->skips++;
            w->wait_over = 0;                                        /* v0.6h */
            w->wait_prev = -1;
            w->wait_cur = 7;
            w->wait_t = slot;
        }
        w->next = slot;
        /* configurable lead; original behavior is 5 ms. */
        while ((t2 = now()) < w->next - w->ll_lead && !w->quit && !w->gone) {
            if (w->pic_jit && !w->ll_prefetched && t2 >= w->next - w->ll_lead - w->pic_jit_s)
                pic_ask(w, t2);                                          /* v0.6f: this frame takes its picture at slot - LEAD */
            pump(w);                                                     /* (what the pad says, as it comes: the timing is in it) */
            pthread_mutex_unlock(&w->mu);
            if (w->next - w->ll_lead - t2 > 0.002) nap();
            pthread_mutex_lock(&w->mu);
        }
    }
    if (w->quit || w->gone) return;
    if (w->pic_jit && !at_once && !w->ll_prefetched) pic_take_wait(w);   /* v0.6f */
    if (w->quit || w->gone) return;
    double t = now();
    int manual = 0;
    int key = w->keyframe && t - w->last_key > 0.25;
    if (w->ll_prefetched) {
        if ((at_once && at_once != 2) ||
            w->ll_prefetch_frame != w->frame) {
            fprintf(stderr, "[LL-ERROR] prefetched frame sequence mismatch\n");
            w->gone = 1; pthread_cond_broadcast(&w->cv); return;
        }
        /* Any new keyframe request remains queued for the next submission. */
        key = 0;
    } else {
        if (key) {
            manual = w->manual_idr_pending;
            w->manual_idr_pending = 0;
            w->keyframe = 0;
            w->last_key = t;

            if (manual)
                ll_manual_idr_log("SUBMIT", w->frame, -1);
        }
        ll_submit_picture(w, w->frame, key, at_once);
    }

    /* Maintain incoming reports, NACKs and hello even during long encodes.
       If closing, still wait for worker completion before freeing resources. */
    while (!w->enc_done) {
        if (!w->quit && !w->gone) { pump(w); w->ll_pump_waits++; }
        if (!w->enc_done) ll_wait_encoder(w);
    }
    int used_prefetch = w->ll_prefetched;
    if (used_prefetch) {
        double began = w->enc_submit_at + w->enc_dispatch_ms / 1000.0;
        double overlap_ms = (fmin(w->ll_enc_finish_at, w->ll_prev_tx_end) -
                             fmax(began, w->ll_prev_tx_start)) * 1000.0;
        w->ll_prefetch_used++;
        if (overlap_ms > 0.0) {
            w->ll_overlap_jobs++;
            w->ll_overlap_ms += overlap_ms;
            if (overlap_ms > w->ll_overlap_max) w->ll_overlap_max = overlap_ms;
        }
        w->ll_prefetched = 0;
    }
    double enc_ms = w->enc_wall_ms;
    w->ll_jobs++;
    w->ll_wall_sum += enc_ms;
    if (enc_ms > w->ll_wall_max) w->ll_wall_max = enc_ms;
    if (enc_ms > 20.0) w->ll_wall20++;
    if (w->enc_cpu_ms >= 0) {
        w->ll_cpu_valid++;
        w->ll_cpu_sum += w->enc_cpu_ms;
        if (w->enc_cpu_ms > w->ll_cpu_max) w->ll_cpu_max = w->enc_cpu_ms;
    }
    w->ll_dispatch_sum += w->enc_dispatch_ms;
    if (w->enc_dispatch_ms > w->ll_dispatch_max)
        w->ll_dispatch_max = w->enc_dispatch_ms;
    {   /* v0.5e: cycles and bytes, with the averages of the encodes that were not slow, to tell "not running" from "much work" */
        unsigned enc_bytes = 0;
        if (w->enc_result > 0 && w->enc_nal)
            for (int i = 0; i < w->enc_nn; i++) enc_bytes += (unsigned)w->enc_nal[i].i_payload;
        if (enc_ms <= 20.0) {
            w->ll_ok_n++; w->ll_bytes_ok_sum += enc_bytes;
            if (w->enc_cyc_m >= 0) { w->ll_cyc_ok_n++; w->ll_cyc_ok_sum += w->enc_cyc_m; }
        } else if (getenv("WUPSTREAM_DEBUG"))
            fprintf(stderr, "[LL-ENC-SLOW] frame=%u wall=%.3fms cpu=%.3fms dispatch=%.3fms cyc=%.1fM cyc_avg=%.1fM bytes=%u bytes_avg=%.0f\n",
                    w->frame, enc_ms, w->enc_cpu_ms, w->enc_dispatch_ms, w->enc_cyc_m,
                    w->ll_cyc_ok_n ? w->ll_cyc_ok_sum / w->ll_cyc_ok_n : -1.0,
                    enc_bytes, w->ll_ok_n ? w->ll_bytes_ok_sum / w->ll_ok_n : -1.0);
    }
    if (w->quit || w->gone) return;
    if (w->enc_result <= 0 || w->enc_nn <= 0 || !w->enc_nal) {
        fprintf(stderr, "[LL-ERROR] encoder failed or delayed output rc=%d nal=%d\n",
                w->enc_result, w->enc_nn);
        w->gone = 1; pthread_cond_broadcast(&w->cv); return;
    }
    x264_nal_t *nal = w->enc_nal;
    int nn = w->enc_nn;
    FILE *dump = w->dump;
    if (!at_once) {
        if (enc_ms > tx_enc_max) tx_enc_max = enc_ms;
        if (enc_ms > 5.0) tx_enc5++;
        if (enc_ms > 10.0) tx_enc10++;
    }
    int len = 0, idr = 0, slice_count = 0;
    static int max_len, max_idr, oversized;
    for (int i = 0; dump && i < nn; i++) fwrite(nal[i].p_payload, 1, nal[i].i_payload, dump);
    for (int i = 0; i < nn; i++) {                                   /* slices: payload only, unescaped */
        if (nal[i].i_type != NAL_SLICE && nal[i].i_type != NAL_SLICE_IDR) continue;
        slice_count++;
        idr |= nal[i].i_type == NAL_SLICE_IDR;
        const uint8_t *d = nal[i].p_payload;
        int n = nal[i].i_payload;
        if (!d || n < 5) {
            fprintf(stderr, "[LL-ERROR] invalid slice payload\n");
            w->gone = 1; pthread_cond_broadcast(&w->cv); return;
        }
        int s = d[2] == 1 ? 3 : 4, zeros = 0;
        for (int k = s + 1; k < n; k++) {
            if (zeros >= 2 && d[k] == 3) { zeros = 0; continue; }
            zeros = d[k] ? 0 : zeros + 1;
            if (len >= WUPSTREAM_W * WUPSTREAM_H * 2) {
                fprintf(stderr, "[LL-ERROR] encoded payload exceeds buffer\n");
                w->gone = 1; pthread_cond_broadcast(&w->cv); return;
            }
            w->slices[len++] = d[k];
        }
    }
        if (len > max_len) max_len = len;
    if (idr && len > max_idr) max_idr = len;

    if (idr && getenv("WUPSTREAM_IDR_TRACE")) {
        fprintf(stderr,
            "[IDR-ENC] frame=%u forced=%d size=%d waiting=%d/%d\n",
            w->frame, key, len, w->wait_prev, w->wait_cur);
    }
    if (len > 158320) oversized++;
    if (getenv("WUPSTREAM_DEBUG") && (idr || len > 158320))
        fprintf(stderr, "FRAME %u: %d bytes (%d paquetes), IDR=%d, max=%d, max-IDR=%d, oversized=%d\n",
                w->frame, len, (len + 1399) / 1400, idr, max_len, max_idr, oversized);
    if (!len || slice_count != 1) {
        fprintf(stderr, "[LL-ERROR] invalid slice count=%d len=%d\n", slice_count, len);
        w->gone = 1; pthread_cond_broadcast(&w->cv); return;
    }
    { int j = w->frame % 8;
      uint8_t *d = realloc(w->kept[j].data, len);
      if (!d) {
          fprintf(stderr, "[LL-ERROR] retransmission cache allocation failed\n");
          w->gone = 1; pthread_cond_broadcast(&w->cv); return;
      }
      memcpy(d, w->slices, len); w->kept[j].data = d;
      w->kept[j].frame = w->frame; w->kept[j].len = len; w->kept[j].idr = idr;
      w->pkt_attempt_frame[j] = w->frame;
      memset(w->pkt_attempt_at[j], 0, sizeof w->pkt_attempt_at[j]);
    }
    /* v0.6f: the next take is the prefetch during this frame's spread: ask for the picture PIC_JIT_MS before the slot */
    int ask_prefetch = w->pic_jit && w->ll_overlap_enabled && !at_once && !idr && !w->extra;
    int asked_prefetch = 0;
    pthread_mutex_unlock(&w->mu);
    int precise_wait = getenv("WUPSTREAM_SPIN") != NULL;
    int hybrid_wait = getenv("WUPSTREAM_HYBRID") != NULL;
    double pk_last = 0;
    while ((t2 = now()) < w->next) {
        if (ask_prefetch && w->next - t2 <= w->pic_jit_s) {
            pthread_mutex_lock(&w->mu);
            pic_ask(w, t2);
            pthread_mutex_unlock(&w->mu);
            ask_prefetch = 0; asked_prefetch = 1;
        }
        if (pump_send() && w->next - t2 > PK_GUARD && t2 - pk_last >= PK_EVERY) {   /* v0.5k: the pad, as it comes */
            pthread_mutex_lock(&w->mu);
            if (!w->quit && !w->gone) { pump(w); w->pk_wait_pumps++; }
            pthread_mutex_unlock(&w->mu);
            pk_last = t2;
            if ((t2 = now()) >= w->next) break;
        }
        double remaining = w->next - t2;
        if (!precise_wait && remaining > (hybrid_wait ? 0.004 : 0.002))
            nap();
    }
    pthread_mutex_lock(&w->mu);
    if (w->quit || w->gone) return;
    if (ask_prefetch) { pic_ask(w, now()); asked_prefetch = 1; }    /* v0.6f: (the slot came before the time to ask) */
    if (w->rumble || w->rumble_sent) { char r[4] = { 'R', (char)w->rumble, 0, 0 }; put(w, r, 4); w->rumble_sent = w->rumble; }   /* (the motor stops 100 ms after the last "on") */
    /* spread over up to 4 ms: the pad's radio talks at 54 Mbit/s */
    double t0 = now();
    if (at_once) {
        tx_burst++;
    } else {
        tx_regular++;
        double late_ms = (t0 - w->next) * 1000.0;
        if (late_ms > tx_late_max) tx_late_max = late_ms;
        if (late_ms > 2.0) tx_late2++;
        if (late_ms > 5.0) tx_late5++;
        if (late_ms > 10.0) tx_late10++;
    }
    if (tx_prev > 0) {
        double gap_ms = (t0 - tx_prev) * 1000.0;
        if (gap_ms > tx_max_gap_ms) tx_max_gap_ms = gap_ms;
        if (gap_ms > 20.0) tx_gaps20++;
        if (gap_ms > 30.0) {
            tx_gaps30++;
            if (getenv("WUPSTREAM_GAP_TRACE"))
                fprintf(stderr,
                    "[TX-GAP] frame=%u gap=%.2fms skip=%d prev=%d cur=%d age_I=%.1fms planned=%.2fms late=%.2fms enc=%.2fms\n",
                    w->frame, gap_ms, slot_skip,
                    w->wait_prev, w->wait_cur,
                    (t0 - w->last_in) * 1000.0,
                    (w->next - tx_prev) * 1000.0,
                    (t0 - w->next) * 1000.0,
                    enc_ms);
            if (slot_skip) diag_skip30++;
            if (!at_once && (w->next - tx_prev) * 1000.0 > 30.0)
                diag_plan30++;
            if (!at_once && (t0 - w->next) * 1000.0 > 5.0)
                diag_late5++;
            if (enc_ms > 10.0) diag_enc10++;
            if (at_once) diag_burst30++;
        }
        if (gap_ms > 50.0) tx_gaps50++;
    }
    if (used_prefetch) {
        double age = (t0 - w->enc_submit_at) * 1000.0;
        if (age > w->ll_prefetch_age_max) w->ll_prefetch_age_max = age;
    }
    if (!at_once) {                                                  /* v0.6f: the picture's age as its frame goes out */
        w->pic_frames++;
        if (w->enc_pic_at > 0) {
            w->pic_new++;
            pic_add(&w->ps_hold, (t0 - w->enc_submit_at) * 1000.0);
            pic_add(&w->ps_age, (t0 - w->enc_pic_at) * 1000.0);
        }
        if (w->pic_frames % 3600 == 0) pic_report(w, "LL-PIC");
        if (w->pic_jit && w->pic_frames % PIC_AUTO_WIN == 0) {       /* v0.6g: is the program answering in time? */
            unsigned late = w->pic_take_late - w->pic_win_late0;
            w->pic_win_late0 = w->pic_take_late;
            w->pic_bad_wins = late >= PIC_AUTO_LATE ? w->pic_bad_wins + 1 : 0;
            if (w->pic_bad_wins >= PIC_AUTO_WINS) {
                w->pic_jit = 0;
                w->pic_auto_off = 1;
                w->pic_want = w->pic_asked = 0;
                pthread_cond_broadcast(&w->cv);                       /* (a wupstream_frame() waiting to be asked) */
                fprintf(stderr, "[LL-PIC-JIT] off by itself at frame %u: the picture was late for the take in %d windows "
                        "of %d frames in a row (%u in the last; %u repeated pictures in all); from now on as v0.6e "
                        "(WUPSTREAM_PIC_JIT=0 does this from the start)\n", w->frame, PIC_AUTO_WINS, PIC_AUTO_WIN, late,
                        w->pic_take_late);
            }
        }
    }
    if (!at_once && w->ll_sr_follow_pending) {
        fprintf(stderr,
            "[LL-REFILL-FOLLOW] frame=%u "
            "gap=%.2fms late=%.2fms enc=%.2fms\n",
            w->frame,
            (t0 - tx_prev) * 1000.0,
            (t0 - w->next) * 1000.0,
            enc_ms);

        w->ll_sr_follow_pending = 0;
    }

    tx_prev = t0;
    int npk = (len + 1399) / 1400, j = w->frame % 8;
    int pkt_age_trace = getenv("WUPSTREAM_PKT_AGE_TRACE") != NULL;
    pthread_mutex_unlock(&w->mu);
    /* 4 ms normal; 8 ms experimental solo para fotogramas regulares. */
    double spread = (!at_once && getenv("WUPSTREAM_SPREAD_8MS")) ? 0.008 : 0.004;
    double span = spread * npk / (npk + 1);
    for (int k = 0; k < npk; k++) {
        while (now() < t0 + span * k / npk) ;                       /* (sub-millisecond waits: sleeping is too coarse) */
        if (w->drop && rand() % w->drop == 0) continue;              /* (WUPSTREAM_DROP: a test of the pad asking again) */
        pthread_mutex_lock(&w->mu);
        if (w->quit || w->gone) return; /* caller expects mu held */
        if (pkt_age_trace && k < 256)
            w->pkt_attempt_at[j][k] = now();
        send_packet(w, j, k);
        /* Last packet has no remaining video work to overlap. */
        if (k + 1 < npk) ll_try_overlap(w, at_once, idr, t0);
        if (pump_send() && !w->quit && !w->gone) { pump(w); w->pk_spread_pumps++; }   /* v0.5k: what the pad said meanwhile */
        pthread_mutex_unlock(&w->mu);
    }
    pthread_mutex_lock(&w->mu);
    if (w->ll_prefetched) w->ll_prev_tx_end = now();
    else if (asked_prefetch) w->pic_late_prefetch++;                 /* v0.6f: asked, but no prefetch in this spread */

    if (manual)
        ll_manual_idr_log("TX-DONE", w->frame, idr);

    w->frame++;
    if (idr) w->extra = 6;
}

/* Smart Refill: consume one already encoded prefetched
   picture. Do not submit another encoder job or insert
   a duplicate encoded NAL. Caller holds w->mu. */


/* Is the pad's queue low now? 1: two reports in a row with 1..cushion-1 waiting, the latest after this send began (the
   rule since LL v0.4); 2 (v0.6b, WUPSTREAM_SR_SHORT=1; v0.6c default): SHORT through PB_SHORT_WIN whole windows since
   the last refill, with a fresh report and no keyframe asked, and (v0.6c, unless SR_SHORT=1) that report below the
   cushion; 0: no. */
static int sr_low(wupstream *w, double t) {
    if (!(w->ll_sr_low_reports < 2 ||
          w->ll_sr_report_at <= 0 ||
          t - w->ll_sr_report_at > 0.015 ||
          w->ll_sr_report_at < tx_prev ||
          w->ll_sr_pending < 1 ||
          w->ll_sr_pending >= (unsigned)w->ll_cushion_base))   /* v0.5h: was > 2 */
        return 1;
    if (sr_short() && w->lq_since_refill >= PB_SHORT_WIN && !w->sq_idr &&
        w->ll_sr_report_at > 0 && t - w->ll_sr_report_at <= 0.015 &&
        (sr_short() == 1 || w->ll_sr_pending < (unsigned)w->ll_cushion_base))   /* v0.6c: not if it came back already */
        return 2;
    return 0;
}

static void ll_smart_refill_try(wupstream *w) {
    if (!w->ll_smart_refill ||
        w->quit || w->gone ||
        w->extra || w->keyframe ||
        w->manual_idr_pending)
        return;

    pump(w);

    if (w->quit || w->gone ||
        w->extra || w->keyframe ||
        w->manual_idr_pending)
        return;

    double t = now();

    if (w->last_key <= 0 ||
        t - w->last_key < 1.0 ||
        t - w->ll_sr_last < 0.500)
        return;

    int rule = sr_low(w, t);                                   /* v0.6b: the old test, or SHORT windows */
    if (!rule)
        return;

    w->ll_sr_candidates++;

    /* Distinguish missing prefetch from busy encoder. */

    if (!w->ll_prefetched ||
        w->ll_prefetch_frame != w->frame) {
        w->ll_sr_absent++;
        w->ll_sr_not_ready++;
        return;
    }

    double regular_slot = w->next;
    double next_slot = regular_slot + w->vper;
    double margin = next_slot - t;

    if (!w->enc_done)
        w->ll_sr_busy++;

    if (margin < 0.008) {
        w->ll_sr_no_slot++;
        return;
    }

    /* Wait only for an existing encoder job.
       Never submit another picture here. */

    if (!w->enc_done) {
        double wait_start = t;

        double deadline = fmin(
            t + 0.002,
            next_slot - 0.008
        );

        if (deadline > t) {
            w->ll_sr_waited++;

            while (!w->enc_done &&
                   !w->quit && !w->gone &&
                   !w->keyframe &&
                   !w->manual_idr_pending &&
                   now() < deadline) {

                pump(w);

                if (w->enc_done ||
                    w->quit || w->gone ||
                    w->keyframe ||
                    w->manual_idr_pending ||
                    now() >= deadline)
                    break;

                ll_wait_encoder(w);
            }

            double waited =
                (now() - wait_start) * 1000.0;

            if (waited > w->ll_sr_wait_max)
                w->ll_sr_wait_max = waited;

            if (w->enc_done)
                w->ll_sr_wait_ready++;
        }
    }

    if (!w->enc_done) {
        w->ll_sr_not_ready++;
        return;
    }

    /* Refresh feedback and repeat all critical checks. */

    pump(w);
    t = now();

    if (w->quit || w->gone ||
        w->extra || w->keyframe ||
        w->manual_idr_pending ||
        !w->ll_prefetched ||
        !w->enc_done ||
        w->ll_prefetch_frame != w->frame ||
        !(rule = sr_low(w, t))) {                              /* v0.6b */

        w->ll_sr_recheck++;
        return;
    }

    margin = next_slot - t;

    if (margin < 0.008 ||
        t - tx_prev < 0.003) {
        w->ll_sr_no_slot++;
        return;
    }

    uint32_t before = w->frame;

    fprintf(stderr,
        "[LL-REFILL-BEGIN] frame=%u pending=%u "
        "age_I=%.2fms margin=%.2fms rule=%s\n",
        before, w->ll_sr_pending,
        (t - w->ll_sr_report_at) * 1000.0,
        margin * 1000.0, rule == 2 ? "short" : "reports");

    w->ll_sr_last = t;
    w->ll_sr_low_reports = 0;
    w->lq_since_refill = 0;                                    /* v0.6b: the windows must see it before another */

    send_picture(w, 2);

    /* Preserve the previous regular slot. */
    w->next = regular_slot;

    double end = now();

    if (w->frame != before) {
        w->ll_sr_sent++;
        w->ll_sr_follow_pending = 1;
        if (rule == 2) w->sr_by_windows++;                     /* v0.6b */
        if (w->lq_on) w->lq_refills++;

        if (end > next_slot)
            w->ll_sr_overrun++;

        fprintf(stderr,
            "[LL-REFILL-DONE] frame=%u "
            "duration=%.2fms remaining=%.2fms\n",
            before,
            (end - t) * 1000.0,
            (next_slot - end) * 1000.0);
    }
}

/* The sender. The pad's decoder stops for good when a refresh comes and it has no frame queued (measured: every second
   or third time). So (1) a cushion of frames is kept waiting on the pad: after every keyframe the same picture goes
   CUSHION more times at once (each almost empty), and (2) every refresh gets a frame: the program's new picture, or,
   when it has none in time (it hitched, or runs at 30 a second), the last one again. */
static void *sender(void *arg) {
    ll_priority("sender");
    wupstream *w = arg;
#ifdef _WIN32
    int f10_prev = !!(GetAsyncKeyState(VK_F10) & 0x8000);
    fprintf(stderr, "[MANUAL-IDR] F10 habilitado.\n");
#endif
    double last_refill = 0;
    unsigned refill_count = 0;
    pthread_mutex_lock(&w->mu);
    while (!w->quit) {
        pump(w);
        if (!w->have_pic || w->gone) { pthread_mutex_unlock(&w->mu); nap(); pthread_mutex_lock(&w->mu); continue; }
#ifdef _WIN32
        int f10 = !!(GetAsyncKeyState(VK_F10) & 0x8000);

        if (f10 && !f10_prev) {
            w->manual_idr_pending = 1;
            w->keyframe = 1;
            ll_manual_idr_log("REQUEST", w->frame, -1);
        }

        f10_prev = f10;
#endif
        send_picture(w, 0);
        while (w->extra > 0 && !w->quit && !w->gone) { w->extra--; send_picture(w, 1); }

        ll_smart_refill_try(w);

        double rn = now();
        if (getenv("WUPSTREAM_REFILL") &&
            !w->quit && !w->gone && !w->keyframe &&
            w->extra == 0 &&
            (getenv("WUPSTREAM_REFILL_CURRENT")
             ? w->wait_cur <= 1
             : (w->wait_prev >= 0 && w->wait_prev <= 1)) &&
            rn - w->last_in < 0.05 &&
            rn - last_refill > 0.25) {
            if (getenv("WUPSTREAM_TIMING_DIAG"))
                fprintf(stderr,
                    "[TX-REFILL-EVENT] frame=%u prev=%d cur=%d age_I=%.1fms since=%.1fms\n",
                    w->frame, w->wait_prev, w->wait_cur,
                    (rn - w->last_in) * 1000.0,
                    last_refill > 0 ? (rn - last_refill) * 1000.0 : -1.0);
            last_refill = rn;
            send_picture(w, 1);
            refill_count++;
        }
    }
    fprintf(stderr,
        "[LL-BUFFER-FINAL] enabled=%d cushion=%d "
        "low_entries=%u restores=%u\n",
        w->ll_adaptive, w->ll_cushion,
        w->ll_buf_low_entries, w->ll_buf_restores);

    fprintf(stderr,
        "[LL-BUFFER-RISK] idr=%u guard=%u "
        "queue=%u gap=%u clean_max=%.3fs\n",
        w->ll_risk_idr, w->ll_risk_guard,
        w->ll_risk_queue, w->ll_risk_gap,
        w->ll_buf_clean_max);

    fprintf(stderr,
        "[LL-REFILL-FINAL] enabled=%d "
        "candidates=%u sent=%u not_ready=%u "
        "no_slot=%u overrun=%u\n",
        w->ll_smart_refill,
        w->ll_sr_candidates,
        w->ll_sr_sent,
        w->ll_sr_not_ready,
        w->ll_sr_no_slot,
        w->ll_sr_overrun);

    fprintf(stderr,
        "[LL-REFILL-WAIT-FINAL] absent=%u busy=%u "
        "waited=%u ready=%u recheck=%u "
        "wait_max=%.3fms\n",
        w->ll_sr_absent,
        w->ll_sr_busy,
        w->ll_sr_waited,
        w->ll_sr_wait_ready,
        w->ll_sr_recheck,
        w->ll_sr_wait_max);

    if (getenv("WUPSTREAM_REFILL"))
        fprintf(stderr, "[TX-REFILL] total=%u\n", refill_count);
    pthread_mutex_unlock(&w->mu);
    return NULL;
}

static void pic_convert(x264_picture_t *pic, const void *pixels, int stride, int format) {
    const uint8_t *px = pixels;
    int ri = format == WUPSTREAM_BGRA ? 2 : 0, bi = 2 - ri;
    uint8_t *Y = pic->img.plane[0], *U = pic->img.plane[1], *V = pic->img.plane[2];
    for (int y = 0; y < WUPSTREAM_H; y++)                                 /* RGB -> I420 (BT.601, limited range) */
        for (int x = 0; x < WUPSTREAM_W; x++) {
            const uint8_t *p = px + y * stride + x * 4;
            int r = p[ri], g = p[1], b = p[bi];
            Y[y * pic->img.i_stride[0] + x] = (uint8_t)(((66 * r + 129 * g + 25 * b + 128) >> 8) + 16);
            if (!(x & 1) && !(y & 1)) {
                U[y / 2 * pic->img.i_stride[1] + x / 2] = (uint8_t)(((-38 * r - 74 * g + 112 * b + 128) >> 8) + 128);
                V[y / 2 * pic->img.i_stride[2] + x / 2] = (uint8_t)(((112 * r - 94 * g - 18 * b + 128) >> 8) + 128);
            }
        }
}

int wupstream_frame(wupstream *w, const void *pixels, int stride, int format) {
    const int conv_trace = getenv("WUPSTREAM_CONV_TRACE") != NULL;
    double lock_begin = conv_trace ? now() : 0.0;
    pthread_mutex_lock(&w->mu);
    double lock_ms = conv_trace ? (now() - lock_begin) * 1000.0 : 0.0;
    while (w->fresh && !w->gone && !w->quit) pthread_cond_wait(&w->cv, &w->mu);
    if (w->gone || w->quit) { pthread_mutex_unlock(&w->mu); return -1; }
    double conv_begin = now();
    if (w->pic_jit && w->pic_back_ready) {                  /* v0.6f: convert outside the lock, then swap it in */
        pthread_mutex_unlock(&w->mu);                       /* (v0.6g: pic_jit may go off meanwhile; pic_back stays) */
        pic_convert(&w->pic_back, pixels, stride, format);
        pthread_mutex_lock(&w->mu);
        x264_picture_t t = w->pic; w->pic = w->pic_back; w->pic_back = t;
    } else
        pic_convert(&w->pic, pixels, stride, format);
    double handed = now();
    double conv_ms = conv_trace ? (handed - conv_begin) * 1000.0 : 0.0;
    pic_add(&w->ps_conv, (handed - conv_begin) * 1000.0);            /* v0.6f */
    if (w->pic_asked) {
        pic_add(&w->ps_answer, (handed - w->pic_want_at) * 1000.0);
        w->pic_asked = 0;
    }
    w->pic_at = handed;
    w->fresh = w->have_pic = 1;
    pthread_cond_broadcast(&w->cv);
    while (w->fresh && !w->gone && !w->quit)
        pthread_cond_wait(&w->cv, &w->mu); /* until private encoder copy accepted */
    if (w->pic_jit) {                                       /* v0.6f: and until the sender asks for the next picture */
        while (w->pic_jit && !w->pic_want && !w->gone && !w->quit)   /* (v0.6g: or PIC_JIT went off by itself) */
            pthread_cond_wait(&w->cv, &w->mu);
        w->pic_want = 0;
    }
    int r = (w->gone || w->quit) ? -1 : 0;
    pthread_mutex_unlock(&w->mu);

    if (conv_trace) {
        static unsigned count;
        static double lock_sum, lock_max, conv_sum, conv_max;

        count++;
        lock_sum += lock_ms;
        conv_sum += conv_ms;

        if (lock_ms > lock_max) lock_max = lock_ms;
        if (conv_ms > conv_max) conv_max = conv_ms;

        if (count % 300 == 0) {
            fprintf(stderr,
                "[CONV-TIMING] samples=%u lock_avg=%.3fms lock_max=%.3fms conv_avg=%.3fms conv_max=%.3fms\n",
                count,
                lock_sum / count,
                lock_max,
                conv_sum / count,
                conv_max);
        }
    }
    return r;
}

int wupstream_audio(wupstream *w, const int16_t *lr, int frames) {
    pthread_mutex_lock(&w->mu); pump(w);
    if (w->gone || w->quit) { pthread_mutex_unlock(&w->mu); return -1; }
    const uint8_t *src = (const uint8_t *)lr;
    int n = frames * 4;
    uint8_t pkt[8 + 1408] = { 'A' };
    while (w->napart + n >= 16) {                                    /* whole 16-byte blocks, up to 1408 bytes each */
        int take = (w->napart + n) / 16 * 16;
        if (take > 1408) take = 1408;
        memcpy(pkt + 4, &w->aseq, 4); w->aseq++;
        memcpy(pkt + 8, w->apart, w->napart);
        memcpy(pkt + 8 + w->napart, src, take - w->napart);
        src += take - w->napart; n -= take - w->napart; w->napart = 0;
        put(w, pkt, 8 + take);
    }
    memcpy(w->apart + w->napart, src, n); w->napart += n;
    pthread_mutex_unlock(&w->mu);
    return 0;
}

int wupstream_mic(wupstream *w, int16_t *samples, int max) {
    pthread_mutex_lock(&w->mu);
    if (!w->mic) { w->mic = 1; w->last_hello = 0; }                  /* (asked for with the next hello) */
    pump(w);
    int n = w->mic_n < max ? w->mic_n : max;
    for (int i = 0; i < n; i++) samples[i] = w->micbuf[(w->mic_w + 48000 - w->mic_n + i) % 48000];
    w->mic_n -= n;
    pthread_mutex_unlock(&w->mu);
    return n;
}

void wupstream_backlight(wupstream *w, int level, int keep) {
    if (level > 6) level = 6;
    pthread_mutex_lock(&w->mu); w->light = level < 1 ? 0x40 : level | (keep ? 0x80 : 0); w->last_hello = 0; pthread_mutex_unlock(&w->mu);
}

void wupstream_rumble(wupstream *w, int on) {
    pthread_mutex_lock(&w->mu);
    if (w->rumble != (on != 0)) { char r[4] = { 'R', (char)(on != 0), 0, 0 }; put(w, r, 4); }   /* at once; the sender says it again with every frame */
    w->rumble = on != 0;
    pthread_mutex_unlock(&w->mu);
}

void wupstream_close(wupstream *w) {
    if (!w) return;
    if (w->sync_ready) {
        pthread_mutex_lock(&w->mu); w->quit = 1; pthread_cond_broadcast(&w->cv); pthread_mutex_unlock(&w->mu);
        if (w->started) pthread_join(w->thread, NULL);
        if (w->enc_started) pthread_join(w->enc_thread, NULL);
        pthread_cond_destroy(&w->cv);
        pthread_mutex_destroy(&w->mu);
    }
    fprintf(stderr, "[LL-OVERLAP-FINAL] enabled=%d lead_ms=%.1f submitted=%u used=%u concurrent=%u overlap_avg=%.3fms overlap_max=%.3fms prefetch_to_tx_max=%.3fms\n",
            w->ll_overlap_enabled, w->ll_lead * 1000.0,
            w->ll_prefetch_submitted, w->ll_prefetch_used, w->ll_overlap_jobs,
            w->ll_overlap_jobs ? w->ll_overlap_ms / w->ll_overlap_jobs : 0.0,
            w->ll_overlap_max, w->ll_prefetch_age_max);
    if (w->ll_jobs)
        fprintf(stderr, "[LL-ENC-FINAL] jobs=%u wall_avg=%.3fms wall_max=%.3fms wall_gt20=%u cpu_valid=%u cpu_avg=%.3fms cpu_max=%.3fms dispatch_avg=%.3fms dispatch_max=%.3fms pump_waits=%u\n",
                w->ll_jobs, w->ll_wall_sum / w->ll_jobs, w->ll_wall_max,
                w->ll_wall20, w->ll_cpu_valid,
                w->ll_cpu_valid ? w->ll_cpu_sum / w->ll_cpu_valid : -1.0,
                w->ll_cpu_max, w->ll_dispatch_sum / w->ll_jobs,
                w->ll_dispatch_max, w->ll_pump_waits);
    if (w->pad.sin_addr.s_addr) for (int i = 0; i < 3; i++) put(w, "Q", 1);
    if (getenv("WUPSTREAM_DEBUG"))
        fprintf(stderr, "[TX-TIMING] >20ms=%u >30ms=%u >50ms=%u max=%.3f ms\n",
                tx_gaps20, tx_gaps30, tx_gaps50, tx_max_gap_ms);
    if (getenv("WUPSTREAM_DEBUG"))
        fprintf(stderr,
            "[TX-GAP30] planned=%u skip=%u late5=%u enc10=%u burst=%u (categorias superpuestas)\n",
            diag_plan30, diag_skip30, diag_late5,
            diag_enc10, diag_burst30);
    if (getenv("WUPSTREAM_DEBUG"))
        fprintf(stderr,
            "[TX-DETAIL] regular=%u burst=%u enc>5=%u enc>10=%u enc-max=%.3fms late>2=%u late>5=%u late>10=%u late-max=%.3fms\n",
            tx_regular, tx_burst, tx_enc5, tx_enc10, tx_enc_max,
            tx_late2, tx_late5, tx_late10, tx_late_max);
    if (getenv("WUPSTREAM_DEBUG"))
        fprintf(stderr,
                "[I-CADENCE] intervalos=%u promedio=%.2fms max=%.2fms >20ms=%u >50ms=%u >75ms=%u\n",
                i_intervals,
                i_intervals ? i_sum_ms / i_intervals : 0.0,
                i_max_ms, i_gt20, i_gt50, i_gt75);
    if (phase_fix() >= 2)                                            /* v0.5j */
        fprintf(stderr, "[LL-PHASE-SUM] fix=%d reacq=%d holds=%d late_held=%d\n",
                phase_fix(), w->phase_reacq, w->phase_holds, w->phase_late_held);
    {   /* v0.5k */
        double span = w->rx_drained_at - w->rx_first;
        fprintf(stderr, "[LL-RX-GAP] pump_send=%d reads=%u unread>2ms=%u unread>5ms=%u max=%.2fms time_in_gaps>2ms=%.1f%% "
                "wait_reads=%u spread_reads=%u\n",
                pump_send(), w->rx_pumps, w->rx_gap2, w->rx_gap5, w->rx_gap_max * 1000.0,
                span > 0 ? 100.0 * w->rx_gap_sum2 / span : 0.0, w->pk_wait_pumps, w->pk_spread_pumps);
    }
    if (w->pic_frames) pic_report(w, "LL-PIC-FINAL");                /* v0.6f */
    if (w->lq_on) lowq_end(w, now(), "close");                       /* v0.6b */
    fprintf(stderr, "[LL-LOW-QUEUE-SUM] sr_short=%d episodes=%d total=%.0fms max=%.0fms ended_refill=%d ended_itself=%d "
            "ended_idr=%d short_refills=%u test_gaps=%d\n",
            sr_short(), w->lq_n, w->lq_total, w->lq_max, w->lq_end_refill, w->lq_end_itself, w->lq_end_idr,
            w->sr_by_windows, w->tg_count);
    if (getenv("WUPSTREAM_DEBUG")) fprintf(stderr, "wupstream: %u frames, %d refreshes skipped for the pad's decoder, refresh %.3f ms, %d refreshes filled with the last picture again, %d packets sent again\n", w->frame, w->skips, w->vper * 1000, w->repeats, w->resent);
    if (w->dump) fclose(w->dump);
    if (w->enc) x264_encoder_close(w->enc);
    if (w->enc_pic_ready) x264_picture_clean(&w->enc_pic);
    if (w->pic_ready) x264_picture_clean(&w->pic);
    if (w->pic_back_ready) x264_picture_clean(&w->pic_back);         /* v0.6f */
    for (int i = 0; i < 8; i++) free(w->kept[i].data);
    closesocket(w->sock); free(w->slices); free(w);
}
