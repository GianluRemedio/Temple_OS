#ifndef KERNEL_CPU_DISPATCH_H_
#define KERNEL_CPU_DISPATCH_H_

#include "k_global.h"
#include "pcb.h"
#include "kernel_procesos.h"

void* atender_kernel_cpu_dispatch(void* arg);
void recibir_nombre_dispatch(int socket);
void enviar_proceso_a_cpu(t_cpu* cpu, t_pcb* pcb);
void recibir_syscall_de_finalizar_proceso(int socket);
void recibir_syscall_de_io(int socket);
void recibir_syscall_init_proc(int socket);
void recibir_syscall_memory_dump(int socket);
#endif