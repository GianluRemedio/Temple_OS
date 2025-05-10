#ifndef KERNEL_H_
#define KERNEL_H_

#include "k_global.h"
#include "iniciar_k.h"
#include "kernel_cpu_dispatch.h"
#include "kernel_cpu_interrupt.h"
#include "kernel_io.h"
#include "kernel_memoria.h"

// Declaraciones de funciones implementadas en kernel.c
t_io* crear_io(int socket);
void anadir_io(t_io* io);
void liberar_io(t_io* io);
void liberar_lista_io();
void* escuchar_conexiones_io(void* _);

#endif // KERNEL_H_
