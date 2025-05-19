#ifndef KERNEL_PROCESOS_H_
#define KERNEL_PROCESOS_H_

#include <commons/log.h>
#include "pcb.h"
#include "k_global.h"
#include <commons/collections/list.h>
#include "../includes/kernel_io.h"
#include "../includes/k_global.h"
#include "kernel_memoria.h"
#include <inttypes.h>
#include "../../utils/includes/codigo_operacion.h"
// Funciones para manejar procesos en el Kernel

t_pcb* buscar_pcb_en_cola(t_list* cola, int pid);
t_pcb* buscar_pcb_en_todas_las_colas(int pid);
void encolar_pcb(t_pcb* pcb, EstadoProceso estado);
void desencolar_pcb(t_pcb* pcb, EstadoProceso estado);
void manejar_syscall_io(t_pcb* pcb, char* nombre_io, int tiempo);
void enviar_procesos_en_espera_a_io(int socket, int pid);
void terminar_proceso(t_pcb* pcb);
#endif // KERNEL_PROCESOS_H_
