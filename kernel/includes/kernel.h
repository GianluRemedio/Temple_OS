// kernel.h
#ifndef KERNEL_H_
#define KERNEL_H_

#include "k_global.h"
#include "iniciar_k.h"
#include "kernel_cpu_dispatch.h"
#include "kernel_cpu_interrupt.h"
#include "kernel_io.h"
#include "kernel_memoria.h"
#include "pcb.h"
#include "kernel_procesos.h"
#include "planificadores.h"
//includes para hacer lo de pulsar enter, porque quiero que el mensaje salga lindo
#include <sys/select.h>  // Para select(), fd_set, timeval

// Solo funciones propias del kernel.c deberían ir acá
t_io* crear_io(int socket);
void anadir_io(t_io* io);
void liberar_lista_io();
void* escuchar_conexiones_io(void* _);
void* escuchar_conexiones_dispatch(void* _);
void* escuchar_conexiones_interrupt(void* _);
t_cpu* crear_cpu(int socket_dispatch, int socket_interrupt);
void* esperar_enter_para_iniciar();
t_cpu* buscar_cpu_por_pid(int pid);
void limpiar_rescursos();
#endif
