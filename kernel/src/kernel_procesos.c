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


void manejar_syscall_io(int pid, int program_counter, char* nombre_io, int tiempo, int socket_cpu) {
    log_debug_seguro(kernel_logger, "## PID: %d - Iniciando manejo de syscall IO", pid);

    // Orden corregido: LISTA_IO → IO → LISTA_CPU → BLOCKED → EXEC → PCB
    pthread_mutex_lock(&mutex_lista_io);
    t_io* io = buscar_io_por_nombre(nombre_io);
    if (io == NULL) {
        log_info_seguro(kernel_logger, "## PID: %d - IO %s no encontrado, proceso pasa a EXIT", pid, nombre_io);
        pthread_mutex_unlock(&mutex_lista_io);
        pthread_mutex_lock(&mutex_blocked);
        pthread_mutex_lock(&mutex_exec);
        t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
        pthread_mutex_unlock(&mutex_blocked);
        pthread_mutex_unlock(&mutex_exec);
        if (pcb != NULL) terminar_proceso(pcb);
        return;
    }
    log_debug_seguro(kernel_logger,"pase mutex lista io en manejar sys io");
    pthread_mutex_lock(&io->mutex_io);
    pthread_mutex_lock(&mutex_lista_cpu);
    pthread_mutex_lock(&mutex_blocked);
    pthread_mutex_lock(&mutex_exec);
    log_debug_seguro(kernel_logger,"pase mutex io->mutex, lista cpu, blocked y exec en manejar sys io");
    t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_exec);
        pthread_mutex_unlock(&mutex_blocked);
        pthread_mutex_unlock(&mutex_lista_cpu);
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
        log_warning_seguro(kernel_logger, "## PID: %d - No se encontró el PCB en cola_exec", pid);
        return;
    }

    pthread_mutex_lock(&pcb->mutex_pcb);
    log_debug_seguro(kernel_logger,"pase mutex pcb en manejar sys io");
    pcb->en_syscall_bloqueante = true;
    if (pcb->esperando_respuesta_desalojo) {
        pcb->esperando_respuesta_desalojo = false;
        sem_post(&sem_desalojo_completado);
    }
    pcb->pc = program_counter;
    pthread_mutex_unlock(&pcb->mutex_pcb);

    mover_pcb_seguro(pcb, EXEC, BLOCKED);

    pcb->tiempo_bloqueo = tiempo;

    t_instancia_io* instancia_libre = buscar_instancia_desocupada(io->lista_instancias_io);
    if (instancia_libre != NULL) {
        enviar_bloqueo_io(instancia_libre->socket, pcb->pid, tiempo);
        instancia_libre->bloqueado = true;
        instancia_libre->proceso_bloqueado = pcb;
    } else {
        list_add(io->lista_procesos_esperando_io, pcb);
    }

    t_cpu* cpu_ejecutando_proceso = buscar_cpu_por_socket_dispatch(socket_cpu);
    if (cpu_ejecutando_proceso != NULL) {
        cpu_ejecutando_proceso->pid_en_ejecucion = -1;
        cpu_ejecutando_proceso->ocupada = false;
        sem_post(&sem_cpu_libre);
    } else {
        log_error_seguro(kernel_logger, "no se encontró CPU para marcar como desocupada durante syscall de IO");
    }

    pthread_mutex_lock(&pcb->mutex_pcb);
     log_debug_seguro(kernel_logger,"pase otra vez mutex pcb en manejar sys io");
    pcb->en_syscall_bloqueante = false;
    pthread_mutex_unlock(&pcb->mutex_pcb);

    pthread_mutex_unlock(&mutex_exec);
    pthread_mutex_unlock(&mutex_blocked);
    pthread_mutex_unlock(&mutex_lista_cpu);
    pthread_mutex_unlock(&io->mutex_io);
    pthread_mutex_unlock(&mutex_lista_io);

    pthread_t hilo;
    if (pthread_create(&hilo, NULL, (void*)pasar_de_blocked_a_suspended_blocked, (void*)pcb) == 0) {
        pthread_detach(hilo);
    } else {
        log_error_seguro(kernel_log_debug, "## PID: %d - Error al crear hilo de suspensión", pid);
    }
}

void enviar_procesos_en_espera_a_io(int socket, int pid, char* nombre_io) {
    log_debug_seguro(kernel_logger, "## PID: %d - Iniciando envío de procesos en espera a IO", pid);

    // Orden corregido: LISTA_IO → IO → READY → SUSP_READY → BLOCKED → SUSP_BLOCKED
    pthread_mutex_lock(&mutex_lista_io);
    t_io* io = buscar_io_por_nombre(nombre_io);
    if (io == NULL) {
        pthread_mutex_unlock(&mutex_lista_io);
        log_error_seguro(kernel_logger, "## PID: %d - IO %s no encontrado", pid, nombre_io);
        return;
    }

    pthread_mutex_lock(&io->mutex_io);
    pthread_mutex_lock(&mutex_ready);
    pthread_mutex_lock(&mutex_suspended_ready);
    pthread_mutex_lock(&mutex_blocked);
    pthread_mutex_lock(&mutex_suspended_blocked);

    t_pcb* pcb = buscar_pcb_en_cola(cola_blocked, pid);
    if (pcb == NULL)
        pcb = buscar_pcb_en_cola(cola_suspended_blocked, pid);

    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_suspended_blocked);
        pthread_mutex_unlock(&mutex_blocked);
        pthread_mutex_unlock(&mutex_suspended_ready);
        pthread_mutex_unlock(&mutex_ready);
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
        log_error_seguro(kernel_logger, "## PID: %d - No se encontró el PCB en ninguna cola", pid);
        return;
    }

    t_instancia_io* instancia = buscar_instancia_por_pid_bloqueado(io->lista_instancias_io, pid);
    if (instancia == NULL) {
        pthread_mutex_unlock(&mutex_suspended_blocked);
        pthread_mutex_unlock(&mutex_blocked);
        pthread_mutex_unlock(&mutex_suspended_ready);
        pthread_mutex_unlock(&mutex_ready);
        pthread_mutex_unlock(&io->mutex_io);
        pthread_mutex_unlock(&mutex_lista_io);
        log_error_seguro(kernel_logger, "## PID: %d - No se encontró la instancia IO correspondiente", pid);
        return;
    }

    if (pcb->estado_actual == BLOCKED) {
        mover_pcb_seguro(pcb, BLOCKED, READY);
        log_debug_seguro(kernel_logger, "## (%d) finalizó IO y pasa a READY", pid);
    } else if (pcb->estado_actual == SUSPENDED_BLOCKED) {
        mover_pcb_seguro(pcb,  SUSPENDED_BLOCKED, SUSPENDED_READY);
        log_debug_seguro(kernel_logger, "## (%d) finalizó IO y pasa a SUSPENDED_READY", pid);
    }

    sem_post(&sem_procesos_en_ready);
    instancia->bloqueado = false;
    instancia->proceso_bloqueado = NULL;

    if (!list_is_empty(io->lista_procesos_esperando_io)) {
        log_debug_seguro(kernel_logger, "mandando pid de proceso en espera a io");
        t_pcb* siguiente_pcb = list_remove(io->lista_procesos_esperando_io, 0);
        if (siguiente_pcb != NULL) {
            enviar_bloqueo_io(instancia->socket, siguiente_pcb->pid, siguiente_pcb->tiempo_bloqueo);
            instancia->bloqueado = true;
            instancia->proceso_bloqueado = siguiente_pcb;
        }
        log_info_seguro(kernel_logger, "## (%d) - Bloqueado por IO: %s", pid, nombre_io);
    }

    pthread_mutex_unlock(&mutex_suspended_blocked);
    pthread_mutex_unlock(&mutex_blocked);
    pthread_mutex_unlock(&mutex_suspended_ready);
    pthread_mutex_unlock(&mutex_ready);
    pthread_mutex_unlock(&io->mutex_io);
    pthread_mutex_unlock(&mutex_lista_io);

    log_debug_seguro(kernel_logger, "desbloquee mutex");
}

void terminar_proceso(t_pcb* pcb) {
    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error_seguro(kernel_logger, "No se pudo conectar a Memoria");
        return;
    }

    // Enviar solicitud de finalización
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
            log_info_seguro(kernel_logger, "## (%d) - Finaliza el proceso", pcb->pid);

            // Liberar CPU
            pthread_mutex_lock(&mutex_lista_cpu);
            t_cpu* cpu = buscar_cpu_por_pid(pcb->pid);
            if (cpu != NULL) {
                cpu->ocupada = false;
                cpu->pid_en_ejecucion = -1;
                sem_post(&sem_cpu_libre);
            }
            pthread_mutex_unlock(&mutex_lista_cpu);

            // Cambiar estado a EXIT de forma segura
            pthread_mutex_t* m_origen = obtener_mutex_por_estado(pcb->estado_actual);
            pthread_mutex_lock(m_origen);
            pthread_mutex_lock(&mutex_exit);
            mover_pcb_seguro(pcb, pcb->estado_actual, EXIT);
            pthread_mutex_unlock(&mutex_exit);
            pthread_mutex_unlock(m_origen);

            // Log de métricas
            log_info_seguro(kernel_logger,
                "## (%d) - Métricas de estado: NEW (%d) (%" PRIu64 "), READY (%d) (%" PRIu64 "), BLOCKED (%d) (%" PRIu64 "), "
                "SUSPENDED_READY (%d) (%" PRIu64 "), SUSPENDED_BLOCKED (%d) (%" PRIu64 "), EXEC (%d) (%" PRIu64 ")",
                pcb->pid,
                pcb->metricas.veces_en_estado[NEW], pcb->metricas.tiempo_en_estado[NEW],
                pcb->metricas.veces_en_estado[READY], pcb->metricas.tiempo_en_estado[READY],
                pcb->metricas.veces_en_estado[BLOCKED], pcb->metricas.tiempo_en_estado[BLOCKED],
                pcb->metricas.veces_en_estado[SUSPENDED_READY], pcb->metricas.tiempo_en_estado[SUSPENDED_READY],
                pcb->metricas.veces_en_estado[SUSPENDED_BLOCKED], pcb->metricas.tiempo_en_estado[SUSPENDED_BLOCKED],
                pcb->metricas.veces_en_estado[EXEC], pcb->metricas.tiempo_en_estado[EXEC]
            );
            destruir_pcb(pcb);
            log_debug_seguro(kernel_logger,"destrui el proceso finalizado");
            pthread_mutex_lock(&mutex_estado_global);
            plp_frenado_por_falta_memoria = false;
            pthread_cond_signal(&cond_estado_cambiado);
            pthread_mutex_unlock(&mutex_estado_global);
        } else {
            log_error_seguro(kernel_logger, "## PID: %d - Error al finalizar el proceso", pcb->pid);
        }
    } else {
        log_error_seguro(kernel_logger, "## PID: %d - Error en la confirmación de finalización de Memoria", pcb->pid);
    }

    close(memoria_fd);
}


// void bloquear_proceso(int pid, Motivo_bloqueo motivo) {
//     // Orden corregido: primero BLOCKED (5), luego LISTA_CPU (9)
//     pthread_mutex_lock(&mutex_blocked);
//     pthread_mutex_lock(&mutex_lista_cpu);

//     t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
//     if (pcb == NULL) {
//         pthread_mutex_unlock(&mutex_lista_cpu);
//         pthread_mutex_unlock(&mutex_blocked);
//         log_error_seguro(kernel_logger, "## PID: %d - No se encontró el PCB", pid);
//         return;
//     }

//     mover_pcb_seguro(pcb, pcb->estado_actual, BLOCKED);

//     t_cpu* cpu = buscar_cpu_por_pid(pid);
//     if (cpu != NULL) {
//         cpu->ocupada = false;
//         cpu->pid_en_ejecucion = -1;
//     } else {
//         log_error_seguro(kernel_logger, "## PID: %d - No se encontró la CPU que estaba ejecutando el proceso", pid);
//     }

//     pthread_mutex_unlock(&mutex_lista_cpu);
//     pthread_mutex_unlock(&mutex_blocked);

//     if (motivo == DUMP) {
//         log_info_seguro(kernel_logger, "## (%d) - Bloqueado por MEMORY DUMP", pcb->pid);
//     }

//     if(motivo != DUMP)
//     {pthread_t hilo;
//     if (pthread_create(&hilo, NULL, (void*)pasar_de_blocked_a_suspended_blocked, (void*)pcb) == 0) {
//         pthread_detach(hilo);
//     } else {
//         log_error_seguro(kernel_log_debug, "## PID: %d - Error al crear hilo de suspensión", pid);
//     }}
// }

void pasar_de_blocked_a_suspended_blocked(t_pcb* pcb) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += TIEMPO_SUSPENSION / 1000;
    ts.tv_nsec += (TIEMPO_SUSPENSION % 1000) * 1000000;
    if (ts.tv_nsec >= 1000000000) {
        ts.tv_sec += 1;
        ts.tv_nsec -= 1000000000;
    }

    // Espera con timeout mientras el proceso esté en BLOCKED
    pthread_mutex_lock(&pcb->mutex_pcb);
    pcb->en_suspension = true;
    while (pcb->estado_actual == BLOCKED) {
        int res = pthread_cond_timedwait(&pcb->cond_estado, &pcb->mutex_pcb, &ts);
        if (res == ETIMEDOUT) break;
    }
    pthread_mutex_unlock(&pcb->mutex_pcb);

    // Ahora tomamos mutex_blocked para evaluar y actuar con seguridad
    pthread_mutex_lock(&mutex_blocked);
    pthread_mutex_lock(&pcb->mutex_pcb);

    if (pcb->estado_actual != BLOCKED) {
        pcb->en_suspension = false;
        pthread_mutex_unlock(&pcb->mutex_pcb);
        pthread_mutex_unlock(&mutex_blocked);
        return;
    }

    pthread_mutex_unlock(&pcb->mutex_pcb);

    log_debug_seguro(kernel_logger, "iniciando suspension de pid:%d", pcb->pid);

    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error_seguro(kernel_logger, "No se pudo conectar a Memoria para suspender el proceso");
        pthread_mutex_lock(&pcb->mutex_pcb);
        pcb->en_suspension = false;
        pthread_mutex_unlock(&pcb->mutex_pcb);
        pthread_mutex_unlock(&mutex_blocked);
        return;
    }

    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pcb->pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SUSPENDER_PROCESO, buffer);
    enviar_paquete(paquete, memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(memoria_fd);
    bool suspension_exitosa = false;
    if (cod_op == CONFIRMAR_SUSPENSION) {
        t_buffer* buffer_respuesta = recibir_buffer(memoria_fd);
        int resultado = extraer_int(buffer_respuesta);
        liberar_buffer(buffer_respuesta);
        suspension_exitosa = (resultado == 1);
    }
    close(memoria_fd);

    if (!suspension_exitosa) {
        log_error_seguro(kernel_logger, "## PID: %d - Error al suspender el proceso", pcb->pid);
        pthread_mutex_lock(&pcb->mutex_pcb);
        pcb->en_suspension = false;
        pthread_mutex_unlock(&pcb->mutex_pcb);
        pthread_mutex_unlock(&mutex_blocked);
        return;
    }

    // Confirmado por Memoria: ahora sí movemos el proceso
    pthread_mutex_lock(&pcb->mutex_pcb);
    pcb->en_suspension = false;
    pthread_mutex_unlock(&pcb->mutex_pcb);
    pthread_mutex_lock(&mutex_suspended_blocked);
    mover_pcb_seguro(pcb, BLOCKED, SUSPENDED_BLOCKED);
    pthread_mutex_unlock(&mutex_suspended_blocked);
    pthread_mutex_unlock(&mutex_blocked);

    pthread_mutex_lock(&mutex_estado_global);
    plp_frenado_por_falta_memoria = false;
    pthread_cond_signal(&cond_estado_cambiado);
    pthread_mutex_unlock(&mutex_estado_global);
}


t_cpu* buscar_cpu_por_pid(int pid) {
    bool buscar_cpu(void* ptr) {
        t_cpu* cpu = (t_cpu*) ptr;
        return cpu->pid_en_ejecucion == pid;
    }

    t_cpu* cpu_encontrada = list_find(lista_cpu, buscar_cpu);

    if (cpu_encontrada != NULL) {
        return cpu_encontrada;
    }
    return NULL;
}


t_cpu* buscar_cpu_por_socket_dispatch(int socket) {
    bool buscar_cpu(void* ptr) {
        t_cpu* cpu = (t_cpu*) ptr;
        return cpu->socket_dispatch == socket;
    }

    t_cpu* cpu_encontrada = list_find(lista_cpu, buscar_cpu);

    if (cpu_encontrada != NULL) {
        return cpu_encontrada;
    } else {
        log_warning_seguro(kernel_logger, "No se encontró CPU para socket dispatch %d", socket);
    }

    return NULL;
}


void solicitar_dump_a_memoria(t_pcb* pcb) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pcb->pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(MEMORY_DUMP, buffer);

    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error_seguro(kernel_logger, "No se pudo conectar a Memoria");
        pthread_mutex_lock(&pcb->mutex_pcb);
        pcb->en_syscall_bloqueante = false;
        pthread_mutex_unlock(&pcb->mutex_pcb);
        return;
    }

    log_debug_seguro(kernel_logger, "voy a solicitar un dump");
    enviar_paquete(paquete, memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(memoria_fd);
    int respuesta = -1;

    if (cod_op == RESPUESTA_MEMORY_DUMP) {
        t_buffer* buffer = recibir_buffer(memoria_fd);
        respuesta = extraer_int(buffer);
        liberar_buffer(buffer);
    }

    if (respuesta == 1) {
        log_info_seguro(kernel_logger, "exito al hacer dump, desbloquando pid:%d", pcb->pid);
        desbloquear_proceso(pcb->pid);
    } else {
        log_info_seguro(kernel_logger, "fallo al hacer dump, finalizando pid:%d", pcb->pid);
        terminar_proceso(pcb);
    }

    //Protección del flag en_syscall_bloqueante
    pthread_mutex_lock(&pcb->mutex_pcb);
    pcb->en_syscall_bloqueante = false;
    pthread_mutex_unlock(&pcb->mutex_pcb);

    close(memoria_fd);
}


void desbloquear_proceso(int pid) {
    pthread_mutex_lock(&mutex_ready);
    pthread_mutex_lock(&mutex_suspended_ready);
    pthread_mutex_lock(&mutex_blocked);

    t_pcb* pcb = buscar_pcb_en_cola(cola_blocked, pid);
    pthread_mutex_t* mutex_estado = &mutex_blocked;

    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_blocked);
        pthread_mutex_lock(&mutex_suspended_blocked);
        pcb = buscar_pcb_en_cola(cola_suspended_blocked, pid);
        mutex_estado = &mutex_suspended_blocked;
        if (pcb == NULL) {
            pthread_mutex_unlock(&mutex_suspended_blocked);
            pthread_mutex_unlock(&mutex_suspended_ready);
            pthread_mutex_unlock(&mutex_ready);
            log_error_seguro(kernel_logger, "No se encontró el PCB con PID %d", pid);
            return;
        }
    }

    pthread_mutex_lock(&pcb->mutex_pcb);
    if (pcb->estado_actual == BLOCKED) {
        pthread_mutex_unlock(&pcb->mutex_pcb);
        mover_pcb_seguro(pcb, pcb->estado_actual, READY);
        log_info_seguro(kernel_logger, "## PID: %d - Proceso desbloqueado y movido a READY", pcb->pid);
        sem_post(&sem_procesos_en_ready);
    } else if (pcb->estado_actual == SUSPENDED_BLOCKED) {
        pthread_mutex_unlock(&pcb->mutex_pcb);
        mover_pcb_seguro(pcb, pcb->estado_actual, SUSPENDED_READY);
        log_info_seguro(kernel_logger, "## PID: %d - Proceso desbloqueado y movido a SUSPENDED_READY", pcb->pid);
    } else {
        // 🔧 Corrección: evitar unlock si no fue bloqueado
        if (pthread_mutex_trylock(&pcb->mutex_pcb) == 0) {
            pthread_mutex_unlock(&pcb->mutex_pcb);
        }
    }

    pthread_mutex_unlock(mutex_estado);
    pthread_mutex_unlock(&mutex_suspended_ready);
    pthread_mutex_unlock(&mutex_ready);
}
