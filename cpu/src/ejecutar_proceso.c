#include "../includes/ejecutar_proceso.h"

void* ejecutar_proceso() {
    log_info(cpu_logger, "Ejecutando proceso con PID: %d y PC inicial: %d", pid_ejecutando, program_counter);

    while (ejecutando_proceso) {
        fetch_instruccion();
        int cod_op = recibir_operacion(socket_memoria_fd);

        if (cod_op != FETCH_INSTRUCCION_RESPUESTA) {
            log_error(cpu_logger, "Error al recibir la instrucción de Memoria. Código de operación: %d", cod_op);
            ejecutando_proceso = false;
            break;
        }

        char* instruccion = recibir_instruccion();
        if (!instruccion) {
            log_error(cpu_logger, "No se pudo recibir la instrucción.");
            ejecutando_proceso = false;
            break;
        }

        char* operacion = leer_palabra(instruccion, 0);
        if (!operacion) {
            log_error(cpu_logger, "No se pudo leer la operación.");
            free(instruccion);
            ejecutando_proceso = false;
            break;
        }

        log_info(cpu_logger, "## PID: %d - Ejecutando: %s", pid_ejecutando, operacion);

        if (strcmp(operacion, "NOOP") == 0) {
            // No hacer nada

        } else if (strcmp(operacion, "GOTO") == 0) {
            char* nuevo_pc_str = leer_palabra(instruccion, 1);
            if (nuevo_pc_str) {
                int nuevo_pc = atoi(nuevo_pc_str);
                program_counter = nuevo_pc;
                log_info(cpu_logger, "Cambiando PC a %d", program_counter);
                free(nuevo_pc_str);
            } else {
                log_error(cpu_logger, "No se pudo leer el nuevo PC.");
            }

            free(operacion);
            free(instruccion);
            checkear_interrupcion();
            continue;

        } 
        else if (strcmp(operacion, "READ") == 0) {
            char* direccion_str = leer_palabra(instruccion, 1);
            char* tamanio_str = leer_palabra(instruccion, 2);

            if (direccion_str && tamanio_str) {
                int direccion_logica = atoi(direccion_str);
                int tamanio = atoi(tamanio_str);
                int direccion_fisica = traducir_direccion_logica(direccion_logica, pid_ejecutando);

                if (direccion_fisica != -1) {
                    t_buffer* buffer = crear_buffer();
                    agregar_int_a_buffer(buffer, pid_ejecutando);
                    agregar_int_a_buffer(buffer, direccion_fisica);
                    agregar_int_a_buffer(buffer, tamanio);

                    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(LEER_MEMORIA, buffer);
                    enviar_paquete(paquete, socket_memoria_fd);
                    liberar_paquete(paquete);

                    log_info(cpu_logger, "PID: %d - READ - Dir. Lógica: %d - Dir. Física: %d - Tamaño: %d",
                            pid_ejecutando, direccion_logica, direccion_fisica, tamanio);

                    int cod_op = recibir_operacion(socket_memoria_fd);
                    if (cod_op == RESPUESTA_LECTURA) {
                        t_buffer* respuesta = recibir_buffer(socket_memoria_fd);
                        char* valor_leido = extraer_string(respuesta);
                        log_info(cpu_logger, "PID: %d - Valor leído: %s", pid_ejecutando, valor_leido);
                        liberar_buffer(respuesta);
                        free(valor_leido);
                    } else {
                        log_error(cpu_logger, "Error al recibir respuesta de lectura.");
                    }

                } else {
                    log_error(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                }
            } else {
                log_error(cpu_logger, "Error al leer parámetros de READ.");
            }

            free(direccion_str);
            free(tamanio_str);
        }
        else if (strcmp(operacion, "WRITE") == 0) {
            char* direccion_str = leer_palabra(instruccion, 1);
            char* valor = leer_palabra(instruccion, 2);

            if (direccion_str && valor) {
                int direccion_logica = atoi(direccion_str);
                int direccion_fisica = traducir_direccion_logica(direccion_logica, pid_ejecutando);

                if (direccion_fisica != -1) {
                    t_buffer* buffer = crear_buffer();
                    agregar_int_a_buffer(buffer, pid_ejecutando);
                    agregar_int_a_buffer(buffer, direccion_fisica);
                    agregar_string_a_buffer(buffer, valor);
                    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(ESCRIBIR_MEMORIA, buffer);
                    enviar_paquete(paquete, socket_memoria_fd);
                    liberar_paquete(paquete);

                    log_info(cpu_logger, "PID: %d - WRITE - Dir. Lógica: %d - Dir. Física: %d - Valor: %s",
                            pid_ejecutando, direccion_logica, direccion_fisica, valor);
                } else {
                    log_error(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                }
            } else {
                log_error(cpu_logger, "Error al leer parámetros de WRITE.");
            }

            free(direccion_str);
            free(valor);

        } else if (strcmp(operacion, "DUMP") == 0) {
           // enviar_syscall_dump_kernel();

        } else if (strcmp(operacion, "INIT_PROC") == 0) {
            char* nombre_archivo = leer_palabra(instruccion, 1);
            char* tamanio_str = leer_palabra(instruccion, 2);
            if (nombre_archivo && tamanio_str) {
                int tamanio = atoi(tamanio_str);
                enviar_syscall_iniciar_proceso_a_kernel(pid_ejecutando, nombre_archivo, tamanio);
            } else {
                log_error(cpu_logger, "Error al leer parámetros de INIT_PROC.");
            }
            free(nombre_archivo);
            free(tamanio_str);

        } else if (strcmp(operacion, "IO") == 0) {
            char* dispositivo = leer_palabra(instruccion, 1);
            char* tiempo_str = leer_palabra(instruccion, 2);
            if (dispositivo && tiempo_str) {
                int tiempo = atoi(tiempo_str);
                log_info(cpu_logger, "Esperando I/O en dispositivo %s durante %d ms", dispositivo, tiempo);
                enviar_syscall_de_io_a_kernel(pid_ejecutando, program_counter, dispositivo, tiempo);
                ejecutando_proceso = false;
            } else {
                log_error(cpu_logger, "Error al leer parámetros de IO.");
            }
            free(dispositivo);
            free(tiempo_str);

        } else if (strcmp(operacion, "EXIT") == 0) {
            log_info(cpu_logger, "Proceso %d finalizado.", pid_ejecutando);
            enviar_syscall_de_finalizacion_proceso_a_kernel(pid_ejecutando);
            ejecutando_proceso = false;

        } else {
            log_error(cpu_logger, "Instrucción desconocida: %s", operacion);
        }

        free(operacion);
        free(instruccion);

        program_counter++;
        checkear_interrupcion();

        if (program_counter > 10) {
            log_info(cpu_logger, "Se ha alcanzado el límite de instrucciones. Finalizando proceso.");
            enviar_syscall_de_finalizacion_proceso_a_kernel(pid_ejecutando);
            ejecutando_proceso = false;
        }
    }

    return NULL;
}



char* leer_palabra(char* instruccion, int palabra_numero) {
    // Divide la instrucción por espacios
    char** partes = string_split(instruccion, " ");

    if (partes == NULL || partes[palabra_numero] == NULL) {
        return NULL;
    }

    char* palabra = strdup(partes[palabra_numero]); // Copiamos la primera palabra

    string_array_destroy(partes); // Liberamos el array de strings
    return palabra;
}
void checkear_interrupcion() {
    pthread_mutex_lock(&mutex_interrupcion);
    if (interrupcion_actual.hay_interrupcion && interrupcion_actual.pid == pid_ejecutando) {
        enviar_respuesta_interrupcion(interrupcion_actual.socket);
        interrupcion_actual.hay_interrupcion = false;
        ejecutando_proceso = false;
    }
    pthread_mutex_unlock(&mutex_interrupcion);
}
