#ifndef CPU_KERNEL_DISPATCH_H_
#define CPU_KERNEL_DISPATCH_H_

#include "cpu_global.h"
#include <pthread.h>
#include "ejecutar_proceso.h"

void atender_cpu_kernel_dispatch();
void enviar_nombre_a_kernel_dispatch();
void recibir_proceso_de_kernel(int socket);
void enviar_syscall_de_finalizacion_proceso_a_kernel(int pid);
void enviar_syscall_de_io_a_kernel(int pid, int pc, char* dispositivo, int tiempo);
void enviar_syscall_iniciar_proceso_a_kernel(int pid, char* nombre_archivo, int tamanio);
void enviar_syscall_dump_kernel(int pid_ejecutando, int program_counter);
#endif
