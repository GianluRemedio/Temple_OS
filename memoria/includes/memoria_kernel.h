#ifndef MEMORIA_KERNEL_H_
#define MEMORIA_KERNEL_H_

#include "m_global.h"

t_proceso_memoria* crear_proceso_memoria(int pid, int tamanio);
t_list* obtener_instrucciones_proceso(char* nombre_archivo_pseudocodigo);
char* obtener_instruccion_memoria(int pid, int program_counter);
void* atender_memoria_kernel(void* arg);
void obtener_instruccion(int socket_kernel);
void recibir_creacion_proceso(int socket_kernel);
int calcular_paginas_necesarias(int tamanio);
void enviarRespuestaInicializacionProceso(int respuesta, int pid);
void enviarRespuestaFinalizacionProceso(int respuesta);
#endif