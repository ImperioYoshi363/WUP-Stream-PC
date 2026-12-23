#ifndef WUP_SPLATOON_MOTION_H
#define WUP_SPLATOON_MOTION_H
/* The GamePad's raw motion sensors -> how fast it pitches, turns and rolls, for SplatPC (2026-12-22).
 * By itself (tests/splatoon_motion_replay.c runs it over a recording), so that it can be checked without a pad.
 * SplatPC adds up the rates it gets and never looks at gravity: in the user's first 6 minutes in Octo Valley its camera
 * ended some 50 degrees away from the pad's real tilt (60 readings a second miss the peaks of quick moves), and turning
 * the pad while it was tilted gave only 70 % of the turn. So:
 *   world  the turn is measured around the vertical, however the pad is tilted;
 *   level  what the game has added up is brought back to the pad's real tilt, by at most a quarter of how fast the
 *          pad moves at that moment: it cannot be seen, and with the pad still the camera stays still. */
#include <math.h>
#include <string.h>

#define SPLAT_PAD_PER_DPS (154000.0 / 1200.0)
#define SPLAT_GAME_DEADZONE 1.146                /* degrees/s: SplatPC takes slower ones (0.02 rad/s) as 0 */
#define SPLAT_REST_N 60                          /* samples (about 1 s) the pad must lie still */
#define SPLAT_DEG 57.29577951308232

typedef struct {
    int world, level;                            /* set these two after splat_motion_init() */
    int rested;                                  /* 1 once the rest value is known; before, everything is 0 */
    double rest[3], spread;                      /* raw; how still the pad was when it was last learnt, degrees/s */
    double up[3];                                /* where up is: x right, y out of the screen, z towards the player */
    double game;                                 /* the pitch the game has added up */
    double last, first;
    int n, lo[3], hi[3], levelled;
    double sum[3];
} splat_motion;

static void splat_motion_init(splat_motion *m) {
    memset(m, 0, sizeof *m);
    m->world = m->level = 1;
    m->last = m->first = -1;
    m->up[1] = 1;
}

/* The gyroscope's value at rest, learnt while the pad lies still. The first time, what counts as still loosens by half a
   degree/s every second (up to 10), so that it also ends in somebody's hands; later ones may only correct it a little:
   a slow, even turn is not rest. */
static void splat_learn_rest(splat_motion *m, double t, const int g[3]) {
    for (int i = 0; i < 3; i++) {
        if (!m->n || g[i] < m->lo[i]) m->lo[i] = g[i];
        if (!m->n || g[i] > m->hi[i]) m->hi[i] = g[i];
        m->sum[i] = (m->n ? m->sum[i] : 0) + g[i];
    }
    if (++m->n < SPLAT_REST_N) return;
    m->n = 0;
    double loose = m->rested ? 1.5 : fmin(10, 1.5 + 0.5 * (t - m->first)), spread = 0, off = 0;
    for (int i = 0; i < 3; i++) {
        spread = fmax(spread, (m->hi[i] - m->lo[i]) / SPLAT_PAD_PER_DPS);
        off = fmax(off, fabs(m->sum[i] / SPLAT_REST_N - m->rest[i]) / SPLAT_PAD_PER_DPS);
    }
    if (spread > loose || off > (m->rested ? 1.0 : 30.0)) return;
    for (int i = 0; i < 3; i++) m->rest[i] += (m->sum[i] / SPLAT_REST_N - m->rest[i]) * (m->rested ? 0.2 : 1.0);
    m->spread = spread;
    m->rested = 1;
}

static double splat_tilt(const double up[3]) { return atan2(-up[2], up[1]) * SPLAT_DEG; }

/* t in seconds; accel, gyro as wupstream_input() gives them; out: pitch, turn, roll in degrees/s */
static void splat_motion_step(splat_motion *m, double t, const int accel[3], const int gyro[3], double out[3]) {
    if (m->first < 0) m->first = m->last = t;
    double dt = t - m->last;
    if (dt > 0.1) dt = 0.1;
    m->last = t;
    splat_learn_rest(m, t, gyro);
    out[0] = out[1] = out[2] = 0;
    if (!m->rested) return;

    const double w[3] = { (gyro[1] - m->rest[1]) / SPLAT_PAD_PER_DPS, (gyro[2] - m->rest[2]) / SPLAT_PAD_PER_DPS,
                          (gyro[0] - m->rest[0]) / SPLAT_PAD_PER_DPS };
    const double a[3] = { -(double)accel[1], -(double)accel[2], (double)accel[0] };
    const double len = sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    double *u = m->up;
    if (!m->levelled) {
        if (len < 4000) return;
        for (int i = 0; i < 3; i++) u[i] = a[i] / len;
        m->game = splat_tilt(u);
        m->levelled = 1;
    }
    /* up: turned with the gyroscope, and drawn slowly (about half a second) to what the accelerometer says while it
       measures little more than gravity (8200 to 8620 per g) */
    const double h = dt / SPLAT_DEG;
    const double d[3] = { u[1] * w[2] - u[2] * w[1], u[2] * w[0] - u[0] * w[2], u[0] * w[1] - u[1] * w[0] };
    for (int i = 0; i < 3; i++) u[i] += d[i] * h;
    if (len > 7600 && len < 9300)
        for (int i = 0; i < 3; i++) u[i] += (a[i] / len - u[i]) * fmin(1, dt * 2);
    const double ul = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    for (int i = 0; i < 3; i++) u[i] /= ul;

    out[0] = w[0];
    out[1] = m->world ? w[0] * u[0] + w[1] * u[1] + w[2] * u[2] : w[1];
    out[2] = w[2];
    if (m->level && u[1] * u[1] + u[2] * u[2] > 0.1) {          /* (on its side the pad has no pitch to speak of) */
        double off = remainder(splat_tilt(u) - m->game, 360);
        const double speed = sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
        const double most = speed > 2 ? speed * 0.25 : 0;
        if (fabs(off) > 75) m->game += off;                      /* (picked up another way round: start again from there) */
        else out[0] += fmax(-most, fmin(most, off * 2));
    }
    if (fabs(out[0]) >= SPLAT_GAME_DEADZONE) m->game += out[0] * dt;
}
#endif
