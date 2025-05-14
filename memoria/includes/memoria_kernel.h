#ifndef MEMORIA_KERNEL_H_
#define MEMORIA_KERNEL_H_

#include "m_global.h"
#include <unistd.h>
#include <string.h>


void obtener_instruccion();
void atender_memoria_kernel();
void obtener_instruccion(int socket_kernel);
void recibir_creacion_proceso(int socket_kernel);

#endif