#ifndef KERNEL_PROCESOS_H_
#define KERNEL_PROCESOS_H_

#include <commons/log.h>
#include "pcb.h"
#include "k_global.h"
#include <commons/collections/list.h>
#include "../includes/kernel_io.h"
#include "../includes/k_global.h"
#include "kernel_memoria.h"
#include "kernel_cpu_interrupt.h"
#include <inttypes.h>
#include "../../utils/includes/codigo_operacion.h"
#include <commons/temporal.h>
// Funciones para manejar procesos en el Kernel
typedef enum{
    IO,
    DESALOJO,
    DUMP,
}Motivo_bloqueo;

t_pcb* buscar_pcb_en_cola(t_list* cola, int pid);



void manejar_syscall_io(int pid, int program_counter,char* nombre_io, int tiempo, int socket);
void enviar_procesos_en_espera_a_io(int socket, int pid, char* nombre_io);
void terminar_proceso(t_pcb* pcb);
//void bloquear_proceso(int pid, Motivo_bloqueo motivo);
void desbloquear_proceso(int pid);
void pasar_de_blocked_a_suspended_blocked(t_pcb* pcb);
t_cpu* buscar_cpu_por_pid(int pid);
t_cpu* buscar_cpu_por_socket_dispatch(int socket);
void solicitar_dump_a_memoria(t_pcb* pcb);
#endif // KERNEL_PROCESOS_H_
