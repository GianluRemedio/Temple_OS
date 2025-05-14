#include "../includes/kernel_procesos.h"
#include <commons/log.h>
#include "../includes/kernel_io.h"
#include "../includes/k_global.h"  // Para acceder a kernel_logger
// Buscar un PCB por PID
t_pcb* buscar_pcb_en_cola(t_list* cola, int pid) {
    bool es_el_pid(void* ptr) {
        t_pcb* pcb = (t_pcb*) ptr;
        return pcb->pid == pid;
    }

    t_pcb* pcb = list_find(cola_ready, es_el_pid);
    if (pcb != NULL) return pcb;
    return NULL;

}

t_pcb* buscar_pcb_en_todas_las_colas(int pid) {
    t_pcb* pcb;

    pcb = buscar_pcb_en_cola(cola_ready, pid);
    if (pcb) return pcb;

    pcb = buscar_pcb_en_cola(cola_blocked, pid);
    if (pcb) return pcb;

    pcb = buscar_pcb_en_cola(cola_exit, pid);
    if (pcb) return pcb;

    pcb = buscar_pcb_en_cola(cola_new, pid);
    if (pcb) return pcb;

    return NULL;
}


// Encolar un PCB en READY
void encolar_en_ready(t_pcb* pcb) {
    cambiar_estado(pcb, READY);
    list_add(cola_ready, pcb);
}

// Manejar syscall IO
void manejar_syscall_io(t_pcb* pcb, char* nombre_io, int tiempo) {
    t_io* io = buscar_io_por_nombre(nombre_io);
    if (io == NULL) {
        cambiar_estado(pcb, EXIT);
        log_info(kernel_logger, "## PID: %d - IO %s no encontrado, proceso pasa a EXIT", pcb->pid, nombre_io);
        list_add(cola_exit, pcb);
    } else {
        cambiar_estado(pcb, BLOCKED);
        if (pcb->nombre_io_en_bloqueo != NULL) {
            free(pcb->nombre_io_en_bloqueo);
        }
        pcb->nombre_io_en_bloqueo = strdup(nombre_io);

        pcb->nombre_io_en_bloqueo = strdup(nombre_io);
        pcb->tiempo_bloqueo = tiempo;
        log_info(kernel_logger, "## PID: %d - Bloqueado por IO: %s", pcb->pid, nombre_io);
        if (!io->bloqueado) {
            enviar_bloqueo_io(io->socket, pcb->pid, tiempo);
            io->bloqueado = true;
        } else {
            list_add(io->lista_procesos_esperando_io, pcb);
        }
    }
}
