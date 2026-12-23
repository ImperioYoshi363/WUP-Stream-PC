#ifndef WUP_X360_BRIDGE_H
#define WUP_X360_BRIDGE_H

#include "wupstream.h"

#ifdef __cplusplus
extern "C" {
#endif

int wup_x360_open(void);
int wup_x360_update(const wupstream_input_t *in);
void wup_x360_close(void);

#ifdef __cplusplus
}
#endif

#endif
