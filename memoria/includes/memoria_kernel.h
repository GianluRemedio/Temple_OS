#ifndef MEMORIA_KERNEL_H_
#define MEMORIA_KERNEL_H_

#include "m_global.h"
#include <commons/string.h>
#include "gestionmemoria.h"
#include "iniciar_m.h"
t_proceso_memoria* crear_proceso_memoria(int pid, int tamanio, char* nombre_archivo_pseudocodigo);
t_list* obtener_instrucciones_proceso(char* nombre_archivo_pseudocodigo);

void* atender_memoria_kernel(void* arg);
void recibir_creacion_proceso(int socket_kernel);
int calcular_paginas_necesarias(int tamanio);
void enviarRespuestaInicializacionProceso(int respuesta, int pid, char* nombre_archivo_pseudocodigo, int socket_kernel);
void enviarRespuestaFinalizacionProceso(int respuesta,int socket_kernel);
//void log_instrucciones(t_list* instrucciones);
void suspender_proceso(int socket_kernel);
void des_suspender_proceso(int socket_kernel);
void confirmar_des_suspension(int respuesta, int pid,int socket_kernel);
void confirmar_suspension(int respuesta, int socket_kernel);
#endif