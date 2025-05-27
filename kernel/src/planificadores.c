#include "../includes/planificadores.h"

void* planificador_largo_plazo(void* _) {
    while (1) {
        if (!estado_STOP && !plp_frenado_por_falta_memoria) {
            sem_wait(&sem_procesos_en_new_o_suspended);

            // Revisar SUSPENDED_READY
            pthread_mutex_lock(&mutex_suspended_ready);
            bool hay_suspendidos = !list_is_empty(cola_suspended_ready);
            if (hay_suspendidos) {
                ordenar_cola_segun_plp(cola_suspended_ready);
                t_pcb* pcb = list_get(cola_suspended_ready, 0);
                pthread_mutex_unlock(&mutex_suspended_ready); // liberar antes de iniciar proceso
                if (solicitar_inicio_proceso(pcb)) {//aca seguramente seria otra funcion, para ver si puede hacer el swap in
                    //OJO: liberar el mutex antes de cambiar estado, ya que cambiar_estado usa mutexes internos
                    cambiar_estado(pcb, READY);
                }
                continue; // ya procesamos uno, volvemos a esperar
            }
            else {
                pthread_mutex_unlock(&mutex_suspended_ready);
            }
            // Revisar NEW
            pthread_mutex_lock(&mutex_new);
            bool hay_new = !list_is_empty(cola_new);
            if (hay_new) {
                ordenar_cola_segun_plp(cola_new);
                t_pcb* pcb = list_get(cola_new, 0);
                pthread_mutex_unlock(&mutex_new); // liberar antes de iniciar proceso
                if (solicitar_inicio_proceso(pcb)) {
                    //OJO: liberar el mutex antes de cambiar estado, ya que cambiar_estado usa mutexes internos
                    cambiar_estado(pcb, READY);
                }
            } else {
                pthread_mutex_unlock(&mutex_new);
            }
        }
    }
    return NULL;
}



void* planificador_corto_plazo(void* _) {
    while (1) {
        sem_wait(&sem_procesos_en_ready);
        pthread_mutex_lock(&mutex_ready);
        bool hay_procesos_en_ready = !list_is_empty(cola_ready);
        if (hay_procesos_en_ready) {
            ordenar_cola_segun_pcp(cola_ready);
            t_pcb* pcb = list_get(cola_ready, 0);
            pthread_mutex_unlock(&mutex_ready);
            //ACA DEBERIAMOS PONER IF PARA DISTINTOS ALGORITMOS

            t_cpu* cpu_libre = obtener_cpu_libre();
            if (cpu_libre != NULL) {
                //OJO: liberar el mutex antes de cambiar estado, ya que cambiar_estado usa mutexes internos
                cambiar_estado(pcb, EXEC);
                enviar_proceso_a_cpu(cpu_libre, pcb);
                cpu_libre->ocupada = true;
                cpu_libre->pid_en_ejecucion = pcb->pid;
            } else {
                    // No hacer nada, el proceso ya está en ready
                    sem_post(&sem_procesos_en_ready); // para que el planificador lo intente de nuevo
            }


        } else {
            pthread_mutex_unlock(&mutex_ready);
        }
    }
    return NULL;
}




bool solicitar_inicio_proceso(t_pcb* pcb) {
    log_info(kernel_logger, "## PID: %d - Solicitando inicio de proceso", pcb->pid);

    pthread_mutex_lock(&hablar_con_memoria_mutex);

    int memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error(kernel_logger, "No se pudo conectar a Memoria");
        pthread_mutex_unlock(&hablar_con_memoria_mutex);
        return false;
    }

    pedido_de_inicializacion_de_proceso(pcb, memoria_fd);

    int cod_op = recibir_operacion(memoria_fd);

    if (cod_op == CONFIRMAR_INICIALIZACION) {
        recibir_confirmacion_inicializacion(memoria_fd);
        close(memoria_fd);
        pthread_mutex_unlock(&hablar_con_memoria_mutex);

        log_info(kernel_log_debug, "confirmacion=%d", pcb->inicializado_en_memoria);
        return pcb->inicializado_en_memoria;
    }

    log_error(kernel_logger, "Memoria rechazó el proceso PID %d", pcb->pid);
    close(memoria_fd);
    pthread_mutex_unlock(&hablar_con_memoria_mutex);

    return false;
}




t_cpu* obtener_cpu_libre() {
    for (int i = 0; i < list_size(lista_cpu); i++) {
        t_cpu* cpu = list_get(lista_cpu, i);
        if (!cpu->ocupada && cpu->socket_dispatch != -1) {
            return cpu;
        }
    }
    return NULL;
}


