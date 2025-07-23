#include "../includes/planificadores.h"

void* planificador_largo_plazo(void* _) {
    while (1) {
        bool continuar = false;

        pthread_mutex_lock(&mutex_estado_global);
        continuar = (!estado_STOP && !plp_frenado_por_falta_memoria);
        pthread_mutex_unlock(&mutex_estado_global);

        if (!continuar) {
            usleep(1000);
            continue;
        }

        sem_wait(&sem_procesos_en_new_o_suspended);

        // 1. Intentar con SUSPENDED_READY
        pthread_mutex_lock(&mutex_ready);
        pthread_mutex_lock(&mutex_suspended_ready);

        if (!list_is_empty(cola_suspended_ready)) {
            log_debug_seguro(kernel_logger,"hay procesos en suspended ready para planificar");
            ordenar_cola_segun_plp(cola_suspended_ready);
            t_pcb* pcb = list_get(cola_suspended_ready, 0);
            log_debug_seguro(kernel_logger,"se ordena la cola sus.ready y se elige el primero");
            if (pcb && solicitar_swap_in(pcb)) {
                log_debug_seguro(kernel_logger,"memoria confirmo swap in");
                mover_pcb_seguro(pcb,SUSPENDED_READY,READY);
                sem_post(&sem_procesos_en_ready);
                log_debug_seguro(kernel_logger,"marco que hay procesos en ready");
            } else {
                sem_post(&sem_procesos_en_new_o_suspended);
            }

            pthread_mutex_unlock(&mutex_suspended_ready);
            pthread_mutex_unlock(&mutex_ready);
            log_debug_seguro(kernel_logger,"libero mutex y hago continue");
            continue;
        }

        pthread_mutex_unlock(&mutex_suspended_ready);
        pthread_mutex_unlock(&mutex_ready);
        // 2. Intentar con NEW
        pthread_mutex_lock(&mutex_ready);
        pthread_mutex_lock(&mutex_new);

        if (!list_is_empty(cola_new)) {
            ordenar_cola_segun_plp(cola_new);
            t_pcb* pcb = list_get(cola_new, 0);

            if (pcb && solicitar_inicio_proceso(pcb)) {
                mover_pcb_seguro(pcb,NEW,READY);
                log_debug_seguro(kernel_logger,"pase el proceso a ready e hice el post");
                sem_post(&sem_procesos_en_ready);
            } else {
                sem_post(&sem_procesos_en_new_o_suspended);
            }
        }

        pthread_mutex_unlock(&mutex_new);
        pthread_mutex_unlock(&mutex_ready);
    }

    return NULL;
}


void* planificador_corto_plazo(void* _) {
    while (1) {
        sem_wait(&sem_procesos_en_ready);

        pthread_mutex_lock(&mutex_ready);
        bool hay_procesos_en_ready = !list_is_empty(cola_ready);
        t_pcb* pcb = NULL;

        if (hay_procesos_en_ready) {
            ordenar_cola_segun_pcp();
            pcb = list_get(cola_ready, 0);
        }

        if (pcb != NULL) {
            t_cpu* cpu_libre = obtener_cpu_libre();

            if (cpu_libre != NULL) {
                // log_debug_seguro(kernel_logger, "hay cpu libre");
                pthread_mutex_lock(&mutex_exec);
                // log_debug_seguro(kernel_logger, "pase mutex execute");
                mover_pcb_seguro(pcb, READY, EXEC);
                enviar_proceso_a_cpu(cpu_libre, pcb);
                cpu_libre->ocupada = true;
                cpu_libre->pid_en_ejecucion = pcb->pid;
                pthread_mutex_unlock(&mutex_exec);
                pthread_mutex_unlock(&mutex_ready);

                log_debug_seguro(kernel_logger, "## PID: %d - Asignado a CPU - nombre: %s",
                                 pcb->pid, pcb->nombre_archivo_pseudocodigo);
                continue;
            }

            else if (strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0) {
                pthread_mutex_lock(&mutex_exec);

                if (!list_is_empty(cola_exec)) {
                    t_pcb* pcb_mas_lento = list_get_maximum(cola_exec, proceso_con_mayor_tiempo_restante);
                   if (pcb_mas_lento && pcb->pid != pcb_mas_lento->pid && siguiente_rafaga(pcb) < tiempo_restante(pcb_mas_lento)) {
                        pthread_mutex_lock(&pcb_mas_lento->mutex_pcb);
                        bool en_syscall = pcb_mas_lento->en_syscall_bloqueante;
                        if (en_syscall) {
                            pthread_mutex_unlock(&pcb_mas_lento->mutex_pcb);
                            pthread_mutex_unlock(&mutex_exec);
                            pthread_mutex_unlock(&mutex_ready);
                            sem_post(&sem_procesos_en_ready);
                            continue;
                        }

                        // log_warning_seguro(kernel_logger,
                        //     "siguiente rafaga de pcb con pid %d:%d, tiempo restante del pcb ejecutando:%d",
                        //     pcb->pid, siguiente_rafaga(pcb), tiempo_restante(pcb_mas_lento));

                        pthread_mutex_lock(&mutex_lista_cpu);
                        t_cpu* cpu_mas_lenta = buscar_cpu_por_pid(pcb_mas_lento->pid);

                        if (cpu_mas_lenta) {
                            enviar_interrupcion_a_cpu(cpu_mas_lenta->socket_interrupt, pcb_mas_lento->pid);
                            pcb_mas_lento->esperando_respuesta_desalojo=true;
                            pthread_mutex_unlock(&pcb_mas_lento->mutex_pcb);
                            log_info_seguro(kernel_logger, "## (%d) - Desalojado por algoritmo SJF/SRT", pcb_mas_lento->pid);
                            pthread_mutex_unlock(&mutex_lista_cpu);
                            pthread_mutex_unlock(&mutex_exec);
                            pthread_mutex_unlock(&mutex_ready);
                            log_warning_seguro(kernel_logger,"esperando respuesta de desalojo para cpu");
                            sem_wait(&sem_desalojo_completado);
                            log_warning_seguro(kernel_logger,"ya recibi respuesta de cpu");
                            // Reordenar la cola READY con las nuevas estimaciones
                            pthread_mutex_lock(&mutex_ready);
                            ordenar_cola_segun_pcp();
                            pthread_mutex_unlock(&mutex_ready);
                            continue;
                        }
                        pthread_mutex_unlock(&pcb_mas_lento->mutex_pcb);
                        pthread_mutex_unlock(&mutex_lista_cpu);
                    }
                }

                pthread_mutex_unlock(&mutex_exec);
            }

            pthread_mutex_unlock(&mutex_ready);
            sem_post(&sem_procesos_en_ready);
        } else {
            pthread_mutex_unlock(&mutex_ready);
        }
    }

    return NULL;
}




bool solicitar_inicio_proceso(t_pcb* pcb) {


    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error_seguro(kernel_logger, "No se pudo conectar a Memoria");

        return false;
    }

    pedido_de_inicializacion_de_proceso(pcb, memoria_fd);

    int cod_op = recibir_operacion(memoria_fd);

    if (cod_op == CONFIRMAR_INICIALIZACION) {
        recibir_confirmacion_inicializacion(memoria_fd, pcb);
        close(memoria_fd);

        return pcb->inicializado_en_memoria;
    }

    log_error_seguro(kernel_logger, "Memoria rechazó el proceso PID %d", pcb->pid);
    close(memoria_fd);


    return false;
}

bool solicitar_swap_in(t_pcb* pcb) {



    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error_seguro(kernel_logger, "No se pudo conectar a Memoria");

        return false;
    }
    log_debug_seguro(kernel_logger, "voy a solicitar swap in");
    pedido_de_swap_in(pcb, memoria_fd);

    int cod_op = recibir_operacion(memoria_fd);

    if (cod_op == CONFIRMAR_DES_SUSPENCION) {
        recibir_confirmacion_inicializacion(memoria_fd, pcb);
        close(memoria_fd);

        return pcb->inicializado_en_memoria;
    }

    log_error_seguro(kernel_logger, "Memoria rechazó el proceso PID %d", pcb->pid);
    close(memoria_fd);


    return false;
}



t_cpu* obtener_cpu_libre() {
    pthread_mutex_lock(&mutex_lista_cpu);
    t_cpu* cpu_libre = NULL;

    for (int i = 0; i < list_size(lista_cpu); i++) {
        t_cpu* cpu = list_get(lista_cpu, i);
        if (!cpu->ocupada && cpu->socket_dispatch != -1) {
            cpu_libre = cpu;
            break;
        }
    }

    pthread_mutex_unlock(&mutex_lista_cpu);
    return cpu_libre;
}



uint64_t tiempo_restante(t_pcb* pcb) {
    if (!pcb || !pcb->temporizador_rafaga) return UINT64_MAX;
    uint64_t ejecutado = temporal_gettime(pcb->temporizador_rafaga);
    return (pcb->estimacion_rafaga_anterior > ejecutado)
        ? pcb->estimacion_rafaga_anterior - ejecutado
        : 0;
}

void* proceso_con_mayor_tiempo_restante(void* elem1, void* elem2) {
    t_pcb* pcb1 = (t_pcb*) elem1;
    t_pcb* pcb2 = (t_pcb*) elem2;

    uint64_t restante1 = tiempo_restante(pcb1);
    uint64_t restante2 = tiempo_restante(pcb2);

    return restante1>=restante2 ? pcb1 : pcb2;
}
