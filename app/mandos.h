#ifndef WUP_PC_MANDOS_H
#define WUP_PC_MANDOS_H
/* The GamePad as a virtual controller, for WUP Stream PC. */
#include "wupstream.h"
#ifdef __cplusplus
extern "C" {
#endif
enum { MANDO_XBOX, MANDO_PS4 };
enum { VIGEM_BIEN, VIGEM_FALTA, VIGEM_NO_RESPONDE };
int  mandos_estado(void);                      /* the ViGEmBus driver: there, not installed, or installed but of no use */
int  mandos_abrir(int tipo, int botones_xbox); /* botones_xbox (only MANDO_XBOX): by position, as on an Xbox controller */
int  mandos_actualizar(const wupstream_input_t *in);
int  mandos_soltar(void);                      /* nothing pressed, sticks at rest */
void mandos_cerrar(void);
#ifdef __cplusplus
}
#endif
#endif
