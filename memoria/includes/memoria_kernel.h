#ifndef MEMORIA_KERNEL_H_
#define MEMORIA_KERNEL_H_

#include "m_global.h"
#include <unistd.h>
#include <string.h>


char* obtener_instruccion_memoria(int pid, int program_counter);
void* atender_memoria_kernel(void* arg);
void obtener_instruccion(int socket_kernel);
void recibir_creacion_proceso(int socket_kernel);
void crear_proceso_memoria(int pid, int tamanio);
int calcular_paginas_necesarias(int tamanio);
#endif