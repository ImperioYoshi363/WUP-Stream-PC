#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
/* as wup_motor.exe: exit code = PRUEBA_ESTADO's file; as the setup: writes PRUEBA_DEJA there, exits with PRUEBA_CODIGO */
int main(void) {
#ifdef INSTALADOR
    Sleep(1200); FILE *f = fopen(getenv("PRUEBA_ESTADO"), "w"); fputs(getenv("PRUEBA_DEJA"), f); fclose(f); return atoi(getenv("PRUEBA_CODIGO"));
#else
    FILE *f = fopen(getenv("PRUEBA_ESTADO"), "r"); int n = 0; if (f) { fscanf(f, "%d", &n); fclose(f); } return n;
#endif
}
