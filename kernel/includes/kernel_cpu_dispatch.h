#ifndef KERNEL_CPU_DISPATCH_H_
#define KERNEL_CPU_DISPATCH_H_

#include "k_global.h"
#include "pcb.h"


void* atender_kernel_cpu_dispatch(void* arg);
void recibir_nombre_dispatch(int socket);
void enviar_proceso_a_cpu(t_cpu* cpu, t_pcb* pcb);
#endif