#include "../includes/planificadores.h"

void* planificador_largo_plazo(void* _) {
    while (1) {
        if (!estado_STOP) {
            
            if(!list_is_empty(cola_suspended_ready)&& !plp_frenado_por_falta_memoria){
                if (strcmp(ALGORITMO_INGRESO_A_READY, "FIFO") == 0) {
                    t_pcb* pcb = list_get(cola_suspended_ready, 0);
                    if (solicitar_inicio_proceso(pcb)) {
                        cambiar_estado(pcb, READY);
                        log_info(kernel_logger, "## PID: %d - Ingresado a READY por FIFO", pcb->pid);
                    }
                }

            }
            else if (!list_is_empty(cola_new) && !plp_frenado_por_falta_memoria){
                if (strcmp(ALGORITMO_INGRESO_A_READY, "FIFO") == 0) {
                    t_pcb* pcb = list_get(cola_new, 0);
                    if (solicitar_inicio_proceso(pcb)) {
                        cambiar_estado(pcb, READY);
                        log_info(kernel_logger, "## PID: %d - Ingresado a READY por FIFO", pcb->pid);
                    }



                } else if (strcmp(ALGORITMO_INGRESO_A_READY, "PMCP") == 0) {
                    // Lógica para Proceso Más Chico Primero


                } else {
                    log_error(kernel_logger, "Algoritmo de ingreso a READY no soportado: %s", ALGORITMO_INGRESO_A_READY);
                }
                }
        }
    }
    return NULL;
}


void* planificador_corto_plazo(void* _) {
    while (1) {
        if (!list_is_empty(cola_ready)) {
            t_pcb* pcb = list_remove(cola_ready, 0);

            if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0) {
                t_cpu* cpu_libre = obtener_cpu_libre();
                if (cpu_libre != NULL) {
                    cambiar_estado(pcb, EXEC);
                    enviar_proceso_a_cpu(cpu_libre, pcb);
                    log_info(kernel_logger, "## PID: %d - Enviado a CPU por FIFO", pcb->pid);
                } else {
                    list_add(cola_ready, pcb); // Reencolar si no hay CPU
                }
            } else {
                log_error(kernel_logger, "Algoritmo de corto plazo no soportado: %s", ALGORITMO_CORTO_PLAZO);
            }
        }

        usleep(100000); // 100ms
    }
    return NULL;
}


bool solicitar_inicio_proceso(t_pcb* pcb) {
    log_info(kernel_logger, "## PID: %d - Solicitando inicio de proceso", pcb->pid);
    // Conexión con Memoria
    memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error(kernel_logger, "No se pudo conectar a Memoria");
        return false;
    }
    handshake_memoria();
    
    pedido_de_inicializacion_de_proceso(pcb);

    int cod_op = recibir_operacion(memoria_fd);
    if (cod_op == CONFIRMAR_INICIALIZACION) {
        recibir_confirmacion_inicializacion(memoria_fd); 
        close(memoria_fd);
        log_info(kernel_log_debug,"confirmacion=%d",pcb->inicializado_en_memoria);
        return pcb->inicializado_en_memoria;
    }

    log_error(kernel_logger, "Memoria rechazó el proceso PID %d", pcb->pid);
    close(memoria_fd);

    return false;
}




t_cpu* obtener_cpu_libre() {
    for (int i = 0; i < list_size(lista_cpu); i++) {
        t_cpu* cpu = list_get(lista_cpu, i);
        if (!cpu->ocupada && cpu->socket_dispatch != -1) {
            cpu->ocupada = true;

            return cpu;
        }
    }
    return NULL;
}


