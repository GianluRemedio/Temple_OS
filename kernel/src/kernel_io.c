#include "../includes/kernel_io.h"



void liberar_io(t_io* io) {
    if (io != NULL) {
        if (io->nombre_io) free(io->nombre_io);
        if (io->lista_procesos_esperando_io) list_destroy(io->lista_procesos_esperando_io);
        if (io->lista_instancias_io) list_destroy(io->lista_instancias_io);

        // Asegurarse de que el mutex esté desbloqueado antes de destruirlo
        pthread_mutex_destroy(&io->mutex_io);

        free(io);
    }
}




t_io* crear_io(char* nombre) {
    t_io* io = malloc(sizeof(t_io));
    if (!io) return NULL;

    io->nombre_io = strdup(nombre);
    io->lista_procesos_esperando_io = list_create();
    io->lista_instancias_io = list_create();

    if (!io->nombre_io || !io->lista_procesos_esperando_io || !io->lista_instancias_io) {
        if (io->nombre_io) free(io->nombre_io);
        if (io->lista_procesos_esperando_io) list_destroy(io->lista_procesos_esperando_io);
        if (io->lista_instancias_io) list_destroy(io->lista_instancias_io);
        free(io);
        return NULL;
    }

    pthread_mutex_init(&io->mutex_io, NULL);
    return io;
}


t_instancia_io* crear_instancia_io(int socket) {
    t_instancia_io* instancia = malloc(sizeof(t_instancia_io));
    if (!instancia) return NULL;

    instancia->bloqueado = false;
    instancia->socket = socket;
    instancia->proceso_bloqueado = NULL;
    return instancia;
}


void anadir_io(t_io* io) {
    pthread_mutex_lock(&mutex_lista_io);
    list_add(lista_io, io);
    pthread_mutex_unlock(&mutex_lista_io);
}



void liberar_lista_io() {
    pthread_mutex_lock(&mutex_lista_io);
    for (int i = 0; i < list_size(lista_io); i++) {
        t_io* io = list_get(lista_io, i);
        liberar_io(io);
    }
    list_destroy(lista_io);
    pthread_mutex_unlock(&mutex_lista_io);

}

t_instancia_io* buscar_instancia_desocupada(t_list* instancias){
    bool esta_desocupada(void* ptr) {
        t_instancia_io* instancia = (t_instancia_io*) ptr;
        return !instancia->bloqueado;
    }
    return list_find(instancias, esta_desocupada);
}
t_instancia_io* buscar_instancia_por_pid_bloqueado(t_list* instancias, int pid) {
    bool esta_bloqueando_a_pid(void* ptr) {
        t_instancia_io* instancia = (t_instancia_io*) ptr;
        return instancia->proceso_bloqueado != NULL && instancia->proceso_bloqueado->pid == pid;
    }
    return list_find(instancias, esta_bloqueando_a_pid);
}

void* atender_kernel_io(void* arg) {
    int fd_io = *((int*)arg);
    log_debug_seguro(kernel_log_debug, "Hilo IO creado para socket %d", fd_io);
    free(arg);

    char* nombre_io_correspondiente = NULL;
    bool salida = true;

    while (salida) {
        int cod_op = recibir_operacion(fd_io);
        log_debug_seguro(kernel_log_debug, "Recibiendo operacion socket:%d", fd_io);

        switch (cod_op) {
            case ENVIAR_NOMBRE_DE_IO_A_KERNEL:
                log_debug_seguro(kernel_log_debug, "Recibiendo nombre de IO desde socket %d", fd_io);
                recibir_nombre_io(fd_io, &nombre_io_correspondiente);
                break;

            case FIN_IO:
                if (nombre_io_correspondiente != NULL) {
                    recibir_fin_io(fd_io, nombre_io_correspondiente);
                } else {
                    log_error_seguro(kernel_logger, "Nombre de IO no definido al recibir FIN_IO");
                }
                break;

            case DESCONEXION:
                manejar_desconexion_io(fd_io, nombre_io_correspondiente);
                salida = false;
                break;

            default:
                log_warning_seguro(kernel_logger, "Operación desconocida recibida. %d", cod_op);
                break;
        }
    }

    if (nombre_io_correspondiente != NULL) {
        free(nombre_io_correspondiente);
    }

    return NULL;
}

void recibir_nombre_io(int fd, char** nombre_io_atender) {
    t_buffer* buffer = recibir_buffer(fd);
    if (buffer == NULL) {
        log_error_seguro(kernel_logger, "Error al recibir buffer con nombre de IO.");
        return;
    }

    char* nombre_io = extraer_string(buffer);
    log_debug_seguro(kernel_log_debug, "Nombre recibido: %s", nombre_io);

    pthread_mutex_lock(&mutex_lista_io); // 🔁 Primero lista global
    t_io* io = buscar_io_por_nombre(nombre_io);

    if (io == NULL) {
        log_debug_seguro(kernel_log_debug, "IO %s no encontrado, se creará uno nuevo", nombre_io);
        io = crear_io(nombre_io);
        if (io == NULL) {
            log_error_seguro(kernel_logger, "No se pudo crear IO");
            free(nombre_io);
            liberar_buffer(buffer);
            pthread_mutex_unlock(&mutex_lista_io);
            return;
        }
        list_add(lista_io, io);
    }

    pthread_mutex_lock(&io->mutex_io); // 🔁 Luego mutex de la instancia específica

    log_debug_seguro(kernel_log_debug, "IO %s ya registrado, se añadirá nueva instancia", nombre_io);
    t_instancia_io* instancia = crear_instancia_io(fd);
    if (instancia == NULL) {
        log_error_seguro(kernel_logger, "No se pudo crear instancia de IO");
        liberar_buffer(buffer);
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
        return;
    }

    list_add(io->lista_instancias_io, instancia);

    if (!list_is_empty(io->lista_procesos_esperando_io)) {
        log_debug_seguro(kernel_log_debug, "Mandando PID de proceso en espera a IO");
        t_pcb* siguiente_pcb = list_remove(io->lista_procesos_esperando_io, 0);
        if (siguiente_pcb != NULL) {
            enviar_bloqueo_io(instancia->socket, siguiente_pcb->pid, siguiente_pcb->tiempo_bloqueo);
            instancia->bloqueado = true;
            instancia->proceso_bloqueado = siguiente_pcb;
        }
    }

    pthread_mutex_unlock(&io->mutex_io);
    pthread_mutex_unlock(&mutex_lista_io);

    log_debug_seguro(kernel_log_debug, "Instancia IO añadida a lista de instancias del IO %s", nombre_io);
    *nombre_io_atender = strdup(nombre_io);
    free(nombre_io);
    liberar_buffer(buffer);
}




void recibir_fin_io(int socket, char* nombre_io) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(kernel_logger, "Error al recibir buffer de fin de IO.");
        return;
    }

    int pid = extraer_int(buffer);
    liberar_buffer(buffer);

    if (nombre_io == NULL) {
        log_error_seguro(kernel_logger, "Nombre de IO nulo al recibir fin de IO.");
        return;
    }

    enviar_procesos_en_espera_a_io(socket, pid, nombre_io);
}


// Enviar un mensaje de bloqueo de kernel a IO
// Envia el PID y el tiempo de bloqueo al IO correspondiente
void enviar_bloqueo_io(int socket, int pid, int tiempo_bloqueo) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, tiempo_bloqueo);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(BLOQUEAR_DISPOSITIVO_IO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}

t_io* buscar_io_por_nombre(char* nombre_io) {
    bool es_el_io(void* ptr) {
        t_io* io = (t_io*) ptr;
        return strcmp(io->nombre_io, nombre_io) == 0;
    }
    return list_find(lista_io, es_el_io);
}

t_instancia_io* buscar_instancia_io_por_socket(int socket, t_list* lista_de_instancias) {
    bool es_la_instancia(void* ptr) {
        t_instancia_io* instancia = (t_instancia_io*) ptr;
        return instancia->socket == socket;
    }
    return list_find(lista_de_instancias, es_la_instancia);
}


void manejar_desconexion_io(int socket, char* nombre_io_corresp) {
    log_error_seguro(kernel_logger, "IO desconectado.");

    if (nombre_io_corresp == NULL) {
        log_error_seguro(kernel_logger, "Fallo al tratar de utilizar nombre del io");
        return;
    }

    pthread_mutex_lock(&mutex_lista_io);
    t_io* io = buscar_io_por_nombre(nombre_io_corresp);
    if (io == NULL) {
        log_error_seguro(kernel_logger, "No se pudo encontrar el IO para el nombre %s", nombre_io_corresp);
        pthread_mutex_unlock(&mutex_lista_io);
        return;
    }

    pthread_mutex_lock(&io->mutex_io);
    t_instancia_io* instancia = buscar_instancia_io_por_socket(socket, io->lista_instancias_io);
    if (instancia == NULL) {
        log_error_seguro(kernel_logger, "No se pudo encontrar instancia de io para socket:%d", socket);
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
        return;
    }

    if (instancia->proceso_bloqueado != NULL) {
        t_pcb* pcb = instancia->proceso_bloqueado;
        instancia->proceso_bloqueado = NULL;
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
        terminar_proceso(pcb);
        log_info_seguro(kernel_logger, "## (%d) - Finaliza el proceso por desconexión de IO (en ejecución)", pcb->pid);
        return;
    }

    log_debug_seguro(kernel_log_debug, "paso a eliminar instancia de io");
    bool fue_removida = list_remove_element(io->lista_instancias_io, instancia);
    log_debug_seguro(kernel_log_debug, "Instancia removida: %s", fue_removida ? "sí" : "no");
    log_debug_seguro(kernel_log_debug, "cantidad de instancias de io actualmente:%d", list_size(io->lista_instancias_io));
    free(instancia);

    if (list_is_empty(io->lista_instancias_io)) {
        log_debug_seguro(kernel_log_debug, "procedo a finalizar todos los procesos que esperan la io, si es que los hay");

        t_list* procesos_a_finalizar = list_create();
        while (!list_is_empty(io->lista_procesos_esperando_io)) {
            t_pcb* pcb_esperando = list_remove(io->lista_procesos_esperando_io, 0);
            list_add(procesos_a_finalizar, pcb_esperando);
        }

        bool fue_removida = list_remove_element(lista_io, io);
        log_debug_seguro(kernel_log_debug, "io removida: %s", fue_removida ? "sí" : "no");

        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_destroy(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);

        for (int i = 0; i < list_size(procesos_a_finalizar); i++) {
            t_pcb* pcb = list_get(procesos_a_finalizar, i);
            log_info_seguro(kernel_logger, "## (%d) - Finaliza el proceso por desconexión de IO (esperando)", pcb->pid);
            terminar_proceso(pcb);
        }

        list_destroy(procesos_a_finalizar);
        free(io);
    } else {
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
    }
}






