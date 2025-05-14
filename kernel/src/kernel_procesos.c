#include "../includes/kernel_procesos.h"

 // Para acceder a kernel_logger
// Buscar un PCB por PID
t_pcb* buscar_pcb_en_cola(t_list* cola, int pid) {
    bool es_el_pid(void* ptr) {
    t_pcb* pcb = (t_pcb*) ptr;
    return pcb->pid == pid;
    }


    t_pcb* pcb = list_find(cola, es_el_pid);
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

    pcb = buscar_pcb_en_cola(cola_exec, pid);
    if (pcb) return pcb;

    pcb = buscar_pcb_en_cola(cola_suspended_ready, pid);
    if (pcb) return pcb;

    pcb = buscar_pcb_en_cola(cola_suspended_blocked, pid);
    if (pcb) return pcb;

    return NULL;
}


// Manejar syscall IO
void manejar_syscall_io(t_pcb* pcb, char* nombre_io, int tiempo) {
    t_io* io = buscar_io_por_nombre(nombre_io);
    if (io == NULL) {
        cambiar_estado(pcb, EXIT);
        log_info(kernel_logger, "## PID: %d - IO %s no encontrado, proceso pasa a EXIT", pcb->pid, nombre_io);

    } else {
        cambiar_estado(pcb, BLOCKED);

        if (pcb->nombre_io_en_bloqueo != NULL) {
            free(pcb->nombre_io_en_bloqueo);
        }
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

void enviar_procesos_en_espera_a_io(int socket, int pid) {
    // Buscar el PCB que terminó su IO
    t_pcb* pcb = buscar_pcb_en_cola(cola_blocked, pid);
    if (pcb == NULL) {
        pcb = buscar_pcb_en_cola(cola_suspended_blocked, pid);
        if (pcb == NULL) {
            log_error(kernel_logger, "No se encontró el PCB con PID %d", pid);
            return;
        }
    }



    // Buscar el IO correspondiente
    t_io* io = buscar_io_por_socket(socket);
    if (io == NULL) {
        log_error(kernel_logger, "No se encontró el IO correspondiente al socket %d", socket);
        return;
    }

    // Marcar IO como libre
    io->bloqueado = false;

    // Mover el proceso que terminó su IO a READY o SUSPENDED_READY
    if (pcb->estado_actual == BLOCKED) {
    cambiar_estado(pcb, READY);
    } else if (pcb->estado_actual == SUSPENDED_BLOCKED) {
    cambiar_estado(pcb, SUSPENDED_READY);
    }

    // Si hay más procesos esperando, despachar el siguiente
    if (!list_is_empty(io->lista_procesos_esperando_io)) {
        t_pcb* siguiente_pcb = list_remove(io->lista_procesos_esperando_io, 0);
        enviar_bloqueo_io(io->socket, siguiente_pcb->pid, siguiente_pcb->tiempo_bloqueo);
        io->bloqueado = true;
    }
}
