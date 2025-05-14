#ifndef KERNEL_PROCESOS_H_
#define KERNEL_PROCESOS_H_

#include "pcb.h"
#include "k_global.h"
#include <commons/collections/list.h>
// Funciones para manejar procesos en el Kernel
t_pcb* crear_pcb(int pid, int tamanio);

t_pcb* buscar_pcb_en_cola(t_list* cola, int pid);
t_pcb* buscar_pcb_en_todas_las_colas(int pid);
void encolar_en_ready(t_pcb* pcb);
void manejar_syscall_io(t_pcb* pcb, char* nombre_io, int tiempo);

#endif // KERNEL_PROCESOS_H_
