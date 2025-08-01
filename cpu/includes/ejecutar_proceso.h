#ifndef EJECUTAR_PROCESO_H_
#define EJECUTAR_PROCESO_H_
#include "cpu_global.h"
#include "cpu_memoria.h"
#include "./cpu_kernel_dispatch.h"
#include "cpu_kernel_interrupt.h"
#include "mmu.h"



void* ejecutar_proceso(void* argumentos);
char* leer_palabra(char* instruccion, int palabra_numero);
void checkear_interrupcion(int pid, int pc, bool* seguir);
void leer_memoria(int direccion_fisica, int tamanio, int nro_pagina, int pid);

#endif