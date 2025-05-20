#ifndef MEMORIA_CPU_H_
#define MEMORIA_CPU_H_

#include "m_global.h"


void* atender_memoria_cpu(void* arg);
void enviar_instruccion(int socket);
char* obtener_instruccion_desde_kernel(int pc, int pid);
void recibir_nombre(int socket);
#endif