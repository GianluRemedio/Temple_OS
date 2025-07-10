#include "../includes/kernel_procesos.h"

 // Para acceder a kernel_logger
// Buscar un PCB por PID
t_pcb* buscar_pcb_en_cola(t_list* cola, int pid) {
    bool es_el_pid(void* ptr) {
        t_pcb* pcb = (t_pcb*) ptr;
        // Si el PID coincide, devolver true
        return pcb->pid == pid;
    }


    t_pcb* pcb = list_find(cola, es_el_pid);
    if (pcb != NULL){
        return pcb;
    };
    return NULL;

}

t_pcb* buscar_pcb_en_todas_las_colas(int pid) {
    t_pcb* pcb;

    pcb = buscar_pcb_en_cola(cola_ready, pid);
    if (pcb) return pcb;

    pcb = buscar_pcb_en_cola(cola_blocked, pid);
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
void manejar_syscall_io(int pid, int program_counter,char* nombre_io, int tiempo) {
    // Buscar el PCB por PID
    //bloqueo de mutex de exec para evitar condiciones de carrera
    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = buscar_pcb_en_cola(cola_exec,pid);
    if (pcb == NULL) {
        //si no se encuentra el PCB en cola_exec se libera el mutex
        pthread_mutex_unlock(&mutex_exec);
        log_error(kernel_logger, "## PID: %d - No se encontró el PCB en cola_exec", pid);
        return;
    }
    t_io* io = buscar_io_por_nombre(nombre_io);
    if (io == NULL) {
        cambiar_estado(pcb, EXIT);
        t_cpu* cpu = buscar_cpu_por_pid(pid);
        if (cpu != NULL) {
            cpu->ocupada = false; // Marcar la CPU como libre
            cpu->pid_en_ejecucion = -1; // Resetear el PID en ejecución
        } else {
            log_error(kernel_logger, "## PID: %d - No se encontró la CPU que estaba ejecutando el proceso", pid);
        }
        pthread_mutex_unlock(&mutex_exec);
        log_info(kernel_logger, "## PID: %d - IO %s no encontrado, proceso pasa a EXIT", pcb->pid, nombre_io);

    } else {
        pcb->pc = program_counter; // Actualizar el PC del PCB para que continúe después de la syscall
        bloquear_proceso(pcb->pid, IO);
        pthread_mutex_unlock(&mutex_exec);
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
    pthread_mutex_t* mutex_estado = NULL;
    pthread_mutex_lock(&mutex_blocked);
    t_pcb* pcb = buscar_pcb_en_cola(cola_blocked, pid);
    mutex_estado = &mutex_blocked;
    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_blocked);
        // Si no se encuentra en BLOCKED, buscar en SUSPENDED_BLOCKED
        pthread_mutex_lock(&mutex_suspended_blocked);
        pcb = buscar_pcb_en_cola(cola_suspended_blocked, pid);
        mutex_estado = &mutex_suspended_blocked;
        if (pcb == NULL) {
            pthread_mutex_unlock(&mutex_suspended_blocked);
            log_error(kernel_logger, "No se encontró el PCB con PID %d", pid);

            return;
        }
    }


    // Buscar el IO correspondiente
    t_io* io = buscar_io_por_socket(socket);
    if (io == NULL) {
        pthread_mutex_unlock(mutex_estado);
        log_error(kernel_logger, "No se encontró el IO correspondiente al socket %d", socket);
        free(mutex_estado);
        return;
    }


    // Mover el proceso que terminó su IO a READY o SUSPENDED_READY
    if (pcb->estado_actual == BLOCKED) {
        pthread_mutex_lock(&mutex_ready);
        cambiar_estado(pcb, READY);
        pthread_mutex_unlock(&mutex_ready);
        log_info(kernel_logger, "## PID: %d - Proceso desbloqueado y movido a READY", pcb->pid);
    } else if (pcb->estado_actual == SUSPENDED_BLOCKED) {
        pthread_mutex_lock(&mutex_suspended_ready);
        cambiar_estado(pcb, SUSPENDED_READY);
        pthread_mutex_unlock(&mutex_suspended_ready);
        log_info(kernel_logger, "## PID: %d - Proceso desbloqueado y movido a SUSPENDED_READY", pcb->pid);
    }
    pthread_mutex_unlock(mutex_estado);

    // Si hay más procesos esperando, despachar el siguiente
    //TODO VER SI NECESITO PONER UN MUTEX PARA LA LISTA DE PROCESOS EN ESPERA
    if (!list_is_empty(io->lista_procesos_esperando_io)) {
        t_pcb* siguiente_pcb = list_remove(io->lista_procesos_esperando_io, 0);
        log_info(kernel_logger, "## PID: %d - Despachando siguiente proceso en espera de IO", siguiente_pcb->pid);
        enviar_bloqueo_io(io->socket, siguiente_pcb->pid, siguiente_pcb->tiempo_bloqueo);
        io->bloqueado = true;
    }
    // Marcar IO como libre
    io->bloqueado = false;
}



void terminar_proceso(t_pcb* pcb) {


    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);

    if (memoria_fd == -1) {
        log_error(kernel_logger, "No se pudo conectar a Memoria");

        return;
    }

    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pcb->pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FINALIZAR_PROCESO, buffer);
    enviar_paquete(paquete, memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(memoria_fd);
    if (cod_op == CONFIRMAR_FINALIZACION) {
        t_buffer* buffer_respuesta = recibir_buffer(memoria_fd);
        int resultado = extraer_int(buffer_respuesta);
        liberar_buffer(buffer_respuesta);

        if (resultado == 1) {
            log_info(kernel_logger, "## PID: %d - Proceso finalizado correctamente", pcb->pid);
            log_info(kernel_logger, "## (%d) - Finaliza el proceso", pcb->pid);
            t_cpu* cpu = buscar_cpu_por_pid(pcb->pid);
            if (cpu != NULL) {
                cpu->ocupada = false;
                cpu->pid_en_ejecucion = -1;
            } else {
                log_error(kernel_logger, "## PID: %d - No se encontró la CPU que estaba ejecutando el proceso", pcb->pid);
            }
            pthread_mutex_t* mutex_estado_a_cambiar = obtener_mutex_por_estado(pcb->estado_actual);

            pthread_mutex_lock(mutex_estado_a_cambiar);
            cambiar_estado(pcb, EXIT);
            pthread_mutex_unlock(mutex_estado_a_cambiar);
            log_info(kernel_logger,
                "## %d - Métricas de estado: NEW (%d) (%" PRIu64 "), READY (%d) (%" PRIu64 "), BLOCKED (%d) (%" PRIu64 "), SUSPENDED_READY (%d) (%" PRIu64 "), SUSPENDED_BLOCKED (%d) (%" PRIu64 "), EXEC (%d) (%" PRIu64 ")",
                pcb->pid,
                pcb->metricas.veces_en_estado[NEW], pcb->metricas.tiempo_en_estado[NEW],
                pcb->metricas.veces_en_estado[READY], pcb->metricas.tiempo_en_estado[READY],
                pcb->metricas.veces_en_estado[BLOCKED], pcb->metricas.tiempo_en_estado[BLOCKED],
                pcb->metricas.veces_en_estado[SUSPENDED_READY], pcb->metricas.tiempo_en_estado[SUSPENDED_READY],
                pcb->metricas.veces_en_estado[SUSPENDED_BLOCKED], pcb->metricas.tiempo_en_estado[SUSPENDED_BLOCKED],
                pcb->metricas.veces_en_estado[EXEC], pcb->metricas.tiempo_en_estado[EXEC]
            );


            destruir_pcb(pcb);

            plp_frenado_por_falta_memoria = false;//abilito el que no este frenado por falta de memoria
        } else {
            log_error(kernel_logger, "## PID: %d - Error al finalizar el proceso", pcb->pid);
        }
    } else {
        log_error(kernel_logger, "## PID: %d - Error en la confirmación de finalización de Memoria", pcb->pid);
    }

    close(memoria_fd);

}



void bloquear_proceso(int pid, Motivo_bloqueo motivo) {
    //el mutex de exec va a ser bloqueado en la funcion que llame a bloquear_proceso
    t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
    if (pcb == NULL) {
        log_error(kernel_logger, "## PID: %d - No se encontró el PCB", pid);
        return;
    }
    pthread_mutex_lock(&mutex_blocked);
    cambiar_estado(pcb, BLOCKED);
    pthread_mutex_unlock(&mutex_blocked);
    //buscar la CPU que lo está ejecutando
    t_cpu* cpu = buscar_cpu_por_pid(pid);
    if (cpu != NULL) {
        cpu->ocupada = false; // Marcar la CPU como libre
        cpu->pid_en_ejecucion = -1; // Resetear el PID en ejecución
    } else {
        log_error(kernel_logger, "## PID: %d - No se encontró la CPU que estaba ejecutando el proceso", pid);
    }
    //segun el motivo de bloqueo, se puede hacer algo diferente
    if (motivo == IO) {
        //no hace falta hacer nada especial, solo se bloquea el proceso
    }
    else if (motivo == DUMP){
        log_info(kernel_logger, "## (%d) - Bloqueado por MEMORY DUMP", pcb->pid);
    }

    pthread_t pasar_de_bloked_a_suspended_blocked;
    pthread_create(&pasar_de_bloked_a_suspended_blocked, NULL, (void*)pasar_de_blocked_a_suspended_blocked, (void*)pcb);
    pthread_detach(pasar_de_bloked_a_suspended_blocked);
}

void pasar_de_blocked_a_suspended_blocked(t_pcb* pcb) {
    t_temporal* temp_blocked = temporal_create();
    bool seguir = true;

    while (seguir) {
        if (pcb->estado_actual != BLOCKED) {
            seguir = false;
            temporal_destroy(temp_blocked);
            return;
        } else if (temporal_gettime(temp_blocked) >= TIEMPO_SUSPENSION) {
            seguir = false;
            temporal_destroy(temp_blocked);
        }
    }
    log_debug(kernel_log_debug,"iniciando suspension de pid:%d",pcb->pid);
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pcb->pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SUSPENDER_PROCESO, buffer);


    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error(kernel_logger, "No se pudo conectar a Memoria para suspender el proceso");

        return;
    }

    enviar_paquete(paquete, memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(memoria_fd);

    if (cod_op == CONFIRMAR_SUSPENSION) {
        t_buffer* buffer_respuesta = recibir_buffer(memoria_fd);
        int resultado = extraer_int(buffer_respuesta);
        liberar_buffer(buffer_respuesta);
        if (resultado == 1) {
            log_info(kernel_logger, "## PID: %d - Proceso suspendido correctamente", pcb->pid);
            pthread_mutex_lock(&mutex_blocked);
            pthread_mutex_lock(&mutex_suspended_blocked);
            cambiar_estado(pcb, SUSPENDED_BLOCKED);
            pthread_mutex_unlock(&mutex_suspended_blocked);
            pthread_mutex_unlock(&mutex_blocked);
            plp_frenado_por_falta_memoria=false;
        } else {
            log_error(kernel_logger, "## PID: %d - Error al suspender el proceso", pcb->pid);
        }
    } else {
        log_error(kernel_logger, "## PID: %d - Error al suspender el proceso, cod_op desconocido", pcb->pid);
    }

    close(memoria_fd);

}


t_cpu* buscar_cpu_por_pid(int pid){
    bool buscar_cpu(void* ptr) {
        t_cpu* cpu = (t_cpu*) ptr;
        return cpu->pid_en_ejecucion == pid;
    }

    t_cpu* cpu_encontrada = list_find(lista_cpu, buscar_cpu);
    if (cpu_encontrada != NULL) {
        return cpu_encontrada;
    } else {
        log_error(kernel_logger, "No se encontró CPU para PID %d", pid);
    }
    return NULL;
}


void solicitar_dump_a_memoria(t_pcb* pcb){
    t_buffer* buffer= crear_buffer();
    agregar_int_a_buffer(buffer,pcb->pid);
    t_paquete* paquete=crear_paquete_con_codigo_de_operacion(MEMORY_DUMP,buffer);

    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error(kernel_logger, "No se pudo conectar a Memoria");

        return;
    }
    log_debug(kernel_log_debug, "voy a solicitar un dump");

    enviar_paquete(paquete, memoria_fd);
    liberar_paquete(paquete);
    int cod_op = recibir_operacion(memoria_fd);
    int respuesta=-1;
    if (cod_op == RESPUESTA_MEMORY_DUMP) {
        t_buffer* buffer=recibir_buffer(memoria_fd);
        respuesta=extraer_int(buffer);
    }

    if(respuesta==1){
        log_info(kernel_logger,"exito al hacer dump, desbloquando pid:%d",pcb->pid);
        desbloquear_proceso(pcb->pid);
    }
    else{
        log_info(kernel_logger,"fallo al hacer dump, finalizando pid:%d",pcb->pid);
        terminar_proceso(pcb);
    }

    close(memoria_fd);
    return;
}
void desbloquear_proceso(int pid){
    pthread_mutex_t* mutex_estado = NULL;
    pthread_mutex_lock(&mutex_blocked);
    t_pcb* pcb = buscar_pcb_en_cola(cola_blocked, pid);
    mutex_estado = &mutex_blocked;
    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_blocked);
        // Si no se encuentra en BLOCKED, buscar en SUSPENDED_BLOCKED
        pthread_mutex_lock(&mutex_suspended_blocked);
        pcb = buscar_pcb_en_cola(cola_suspended_blocked, pid);
        mutex_estado = &mutex_suspended_blocked;
        if (pcb == NULL) {
            pthread_mutex_unlock(&mutex_suspended_blocked);
            log_error(kernel_logger, "No se encontró el PCB con PID %d", pid);

            return;
        }
    }
    // Mover el proceso que terminó su IO a READY o SUSPENDED_READY
    if (pcb->estado_actual == BLOCKED) {
        pthread_mutex_lock(&mutex_ready);
        cambiar_estado(pcb, READY);
        pthread_mutex_unlock(&mutex_ready);
        log_info(kernel_logger, "## PID: %d - Proceso desbloqueado y movido a READY", pcb->pid);
    } else if (pcb->estado_actual == SUSPENDED_BLOCKED) {
        pthread_mutex_lock(&mutex_suspended_ready);
        cambiar_estado(pcb, SUSPENDED_READY);
        pthread_mutex_unlock(&mutex_suspended_ready);
        log_info(kernel_logger, "## PID: %d - Proceso desbloqueado y movido a SUSPENDED_READY", pcb->pid);
    }
    pthread_mutex_unlock(mutex_estado);
}