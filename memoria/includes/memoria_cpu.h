#ifndef MEMORIA_CPU_H_
#define MEMORIA_CPU_H_

#include "m_global.h"
#include "gestionmemoria.h"

void* atender_memoria_cpu(void* arg);
void enviar_instruccion(int socket);

char* obtener_instruccion_memoria(int pid, int program_counter);
void obtener_instruccion(int socket_cpu);
void recibir_nombre(int socket);
#endif