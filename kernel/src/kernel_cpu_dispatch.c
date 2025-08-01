#include "../includes/kernel_cpu_dispatch.h"

void* atender_kernel_cpu_dispatch(void* arg) {
    int fd_dispatch = *((int*)arg);
    free(arg);

    bool salida = true;
    while (salida) {
        int cod_op = recibir_operacion(fd_dispatch);
        switch (cod_op) {
            case ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL:
                recibir_nombre_dispatch(fd_dispatch);
                break;
            case FINALIZO_PROCESO:
                recibir_syscall_de_finalizar_proceso(fd_dispatch);
                break;
            case SYSCALL_IO:
                recibir_syscall_de_io(fd_dispatch);
                break;
            case SYSCALL_INIT_PROC:
                recibir_syscall_init_proc(fd_dispatch);
                break;
            case SYSCALL_DUMP_MEMORY:
                recibir_syscall_memory_dump(fd_dispatch);
                break;
            case -1:
                log_error_seguro(kernel_logger, "DESCONEXION CPU - DISPATCH");
                salida = false;
                break;
            default:
                log_warning_seguro(kernel_logger, "Operacion desconocida. No quieras meter la pata");
                break;
        }
    }
    return NULL;
}


void recibir_nombre_dispatch(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) return;

    char* nombre = extraer_string(buffer);
    emparejar_cpu_por_nombre(nombre, socket, true);
    free(nombre);
    liberar_buffer(buffer);
}




void enviar_proceso_a_cpu(t_cpu* cpu, t_pcb* pcb) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pcb->pid);
    agregar_int_a_buffer(buffer, pcb->pc);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(EJECUTAR_PROCESO, buffer);
    enviar_paquete(paquete, cpu->socket_dispatch);
    liberar_paquete(paquete);
}


void recibir_syscall_de_finalizar_proceso(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(kernel_logger, "Error al recibir buffer con syscall de finalizar proceso.");
        return;
    }

    int pid = extraer_int(buffer);
    liberar_buffer(buffer);

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = buscar_pcb_en_cola(cola_exec,pid);
    pthread_mutex_unlock(&mutex_exec);
    if (pcb == NULL) {
        log_error_seguro(kernel_logger, "No se encontró el PCB con PID %d", pid);
        return;
    }

    log_info_seguro(kernel_logger, "## %d - Solicito syscall - EXIT ", pid);
    pthread_mutex_lock(&pcb->mutex_pcb);
    pcb->en_syscall_bloqueante = true;
    if (pcb->esperando_respuesta_desalojo) {
        pcb->esperando_respuesta_desalojo = false;
        sem_post(&sem_desalojo_completado);
    }
    pthread_mutex_unlock(&pcb->mutex_pcb);

    terminar_proceso(pcb);
}


void recibir_syscall_de_io(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(kernel_logger, "Error al recibir buffer con syscall de IO.");
        return;
    }

    int pid = extraer_int(buffer);
    int program_counter = extraer_int(buffer);
    int tiempo_bloqueo = extraer_int(buffer);
    char* nombre_io = extraer_string(buffer);
    liberar_buffer(buffer);

    log_info_seguro(kernel_logger, "## %d - Solicito syscall - IO ", pid);
    manejar_syscall_io(pid, program_counter, nombre_io, tiempo_bloqueo, socket);
    //free(nombre_io);
}


void recibir_syscall_init_proc(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(kernel_logger, "Error al recibir buffer con syscall de inicialización de proceso.");
        return;
    }

    int pid = extraer_int(buffer);
    char* nombre_archivo = extraer_string(buffer);
    int tamanio = extraer_int(buffer);
    liberar_buffer(buffer);

    log_info_seguro(kernel_logger, "## %d - Solicito syscall - INIT_PROC ", pid);
    crear_pcb(tamanio, nombre_archivo);
    //free(nombre_archivo);
}


void recibir_syscall_memory_dump(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(kernel_logger, "Error al recibir buffer con syscall de memory dump.");
        return;
    }

    int pid = extraer_int(buffer);
    int pc = extraer_int(buffer);
    liberar_buffer(buffer);

    pthread_mutex_lock(&mutex_blocked);
    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_exec);
        pthread_mutex_unlock(&mutex_blocked);
        log_error_seguro(kernel_logger, "Error al buscar PCB para memory dump");
        return;
    }

    pcb->pc = pc;
    log_info_seguro(kernel_logger, "## %d - Solicito syscall - MEMORY DUMP ", pid);

    // Protección del flag en_syscall_bloqueante
    pthread_mutex_lock(&pcb->mutex_pcb);
    pcb->en_syscall_bloqueante = true;
    if (pcb->esperando_respuesta_desalojo) {
        pcb->esperando_respuesta_desalojo = false;
        sem_post(&sem_desalojo_completado);
    }
    pthread_mutex_unlock(&pcb->mutex_pcb);

    log_info_seguro(kernel_logger, "## (%d) - Bloqueado por MEMORY DUMP", pcb->pid);
    mover_pcb_seguro(pcb, pcb->estado_actual, BLOCKED);

    pthread_mutex_unlock(&mutex_exec);
    pthread_mutex_unlock(&mutex_blocked);

    pthread_mutex_lock(&mutex_lista_cpu);
    t_cpu* cpu = buscar_cpu_por_pid(pid);
        if (cpu != NULL) {
            cpu->ocupada = false;
            cpu->pid_en_ejecucion = -1;
            sem_post(&sem_cpu_libre);
        } else {
            log_error_seguro(kernel_logger, "## PID: %d - No se encontró la CPU que estaba ejecutando el proceso", pid);
        }

    pthread_mutex_unlock(&mutex_lista_cpu);

    //Validación adicional antes de solicitar el dump
    if (pcb != NULL) {
        solicitar_dump_a_memoria(pcb);
    }
}

