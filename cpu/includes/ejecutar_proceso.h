#ifndef EJECUTAR_PROCESO_H_
#define EJECUTAR_PROCESO_H_
#include "cpu_global.h"
#include "cpu_memoria.h"
#include "./cpu_kernel_dispatch.h"
#include "cpu_kernel_interrupt.h"
#include <string.h>

void* ejecutar_proceso();
char* leer_palabra(char* instruccion, int palabra_numero);
void checkear_interrupcion();

#endif