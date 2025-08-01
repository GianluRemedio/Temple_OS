#ifndef KERNEL_CPU_INTERRUPT_H_
#define KERNEL_CPU_INTERRUPT_H_

#include "k_global.h"
#include "kernel_procesos.h"


void* atender_kernel_cpu_interrupt(void* arg);
void recibir_nombre_interrupt(int socket);
//void mostrar_cpus_registradas();
void enviar_interrupcion_a_cpu(int socket, int pid);
void recibir_respuesta_de_interrupcion(int socket);
#endif