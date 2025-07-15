#include "../includes/ejecutar_proceso.h"

void* ejecutar_proceso() {
    int pid_local, pc_local;
    pthread_mutex_lock(&mutex_contexto_proceso);
    pid_local = pid_ejecutando;
    pc_local = program_counter;
    pthread_mutex_unlock(&mutex_contexto_proceso);
    log_info(cpu_logger, "Ejecutando proceso con PID: %d y PC inicial: %d", pid_local, pc_local);

    while (ejecutando_proceso) {
        pthread_mutex_lock(&mutex_contexto_proceso);
        int pc_actual = program_counter;
        pthread_mutex_unlock(&mutex_contexto_proceso);
        log_info(cpu_logger, "## PID: %d - FETCH - Program Counter: %d", pid_local, pc_actual);
        pthread_mutex_lock(&mutex_hablar_con_memoria);
        fetch_instruccion();
        int cod_op = recibir_operacion(socket_memoria_fd);

        if (cod_op != FETCH_INSTRUCCION_RESPUESTA) {
            pthread_mutex_unlock(&mutex_hablar_con_memoria);
            log_error(cpu_logger, "Error al recibir la instrucción de Memoria. Código de operación: %d", cod_op);
            ejecutando_proceso = false;
            break;
        }

        char* instruccion = recibir_instruccion();
        pthread_mutex_unlock(&mutex_hablar_con_memoria);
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
                int nro_pagina = direccion_logica / TAM_PAGINA;
                int offset = direccion_logica % TAM_PAGINA;

                char* contenido = buscar_en_cache(pid_ejecutando, nro_pagina);
                if (contenido) {
                    log_info(cpu_logger, "PID: %d - Cache Hit - Pagina: %d", pid_ejecutando, nro_pagina);
                    char* valor_leido = strndup(contenido + offset, tamanio);
                    log_info(cpu_logger, "PID: %d - Valor leído: %s", pid_ejecutando, valor_leido);
                    free(valor_leido);
                } else {
                    log_info(cpu_logger, "PID: %d - Cache Miss - Pagina: %d", pid_ejecutando, nro_pagina);
                    int direccion_fisica = traducir_direccion_logica(direccion_logica, pid_ejecutando);
                    if (direccion_fisica != -1) {
                        leer_memoria(direccion_fisica,tamanio,nro_pagina);
                        // t_buffer* buffer = crear_buffer();
                        // agregar_int_a_buffer(buffer, pid_ejecutando);
                        // agregar_int_a_buffer(buffer, direccion_fisica);
                        // agregar_int_a_buffer(buffer, tamanio);
                        // t_paquete* paquete = crear_paquete_con_codigo_de_operacion(LEER_MEMORIA, buffer);
                        // enviar_paquete(paquete, socket_memoria_fd);
                        // liberar_paquete(paquete);

                        // int cod_op = recibir_operacion(socket_memoria_fd);
                        // if (cod_op == RESPUESTA_LECTURA) {
                        //     t_buffer* respuesta = recibir_buffer(socket_memoria_fd);
                        //     char* valor_leido = extraer_string(respuesta);
                        //     agregar_a_cache(pid_ejecutando, nro_pagina, valor_leido, false);
                        //     log_info(cpu_logger, "PID: %d - Cache Add - Pagina: %d", pid_ejecutando, nro_pagina);
                        //     log_info(cpu_logger, "PID: %d - Valor leído: %s", pid_ejecutando, valor_leido);
                        //     liberar_buffer(respuesta);
                        //     free(valor_leido);
                        // } else {
                        //     log_error(cpu_logger, "Error al recibir respuesta de lectura.");
                        // }
                    } else {
                        log_error(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                    }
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
                int nro_pagina = direccion_logica / TAM_PAGINA;
                int offset = direccion_logica % TAM_PAGINA;
                int longitud = strlen(valor); // asumimos que querés escribir todo el string

                char* contenido = buscar_en_cache(pid_ejecutando, nro_pagina);
                if (contenido) {
                    log_info(cpu_logger, "PID: %d - Cache Hit - Pagina: %d", pid_ejecutando, nro_pagina);
                    agregar_a_cache(pid_ejecutando, nro_pagina, valor, offset, longitud, true);
                } else {
                    log_info(cpu_logger, "PID: %d - Cache Miss - Pagina: %d", pid_ejecutando, nro_pagina);
                    int direccion_fisica = traducir_direccion_logica(direccion_logica, pid_ejecutando);
                    if (direccion_fisica != -1) {
                        leer_memoria(direccion_fisica - offset, TAM_PAGINA, nro_pagina); // leer página completa
                        agregar_a_cache(pid_ejecutando, nro_pagina, valor, offset, longitud, true);
                    } else {
                        log_error(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                    }
                }

                log_info(cpu_logger, "PID: %d - WRITE - Dir. Lógica: %d - Valor: %s", pid_ejecutando, direccion_logica, valor);
            } else {
                log_error(cpu_logger, "Error al leer parámetros de WRITE.");
            }
            free(direccion_str);
            free(valor);
        }

         else if (strcmp(operacion, "DUMP_MEMORY") == 0) {
            enviar_syscall_dump_kernel(pid_ejecutando,program_counter+1);
            limpiar_cache_de_pid(pid_ejecutando);
            limpiar_tlb_de_pid(pid_ejecutando);
            ejecutando_proceso = false;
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
                enviar_syscall_de_io_a_kernel(pid_ejecutando, program_counter+1, dispositivo, tiempo);
                limpiar_cache_de_pid(pid_ejecutando);
                limpiar_tlb_de_pid(pid_ejecutando);
                ejecutando_proceso = false;
            } else {
                log_error(cpu_logger, "Error al leer parámetros de IO.");
            }
            free(dispositivo);
            free(tiempo_str);

        } else if (strcmp(operacion, "EXIT") == 0) {
            log_info(cpu_logger, "Proceso %d finalizado.", pid_ejecutando);
            limpiar_cache_de_pid(pid_ejecutando);
            limpiar_tlb_de_pid(pid_ejecutando);

            enviar_syscall_de_finalizacion_proceso_a_kernel(pid_ejecutando);
            ejecutando_proceso = false;

        } else {
            log_error(cpu_logger, "Instrucción desconocida: %s", operacion);
        }

        free(operacion);
        free(instruccion);
        log_debug(cpu_logger,"aumento pc y checkeo interrupciones");
        program_counter++;
        checkear_interrupcion();
        if (!ejecutando_proceso) break;

    }
    log_debug(cpu_logger,"pid actual:%d", pid_ejecutando);
    // if (pid_ejecutando != -1) {
    //     limpiar_tlb_de_pid(pid_ejecutando);
    //     limpiar_cache_de_pid(pid_ejecutando);
    // }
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
    pthread_mutex_lock(&mutex_contexto_proceso);

    if (interrupcion_actual.hay_interrupcion && interrupcion_actual.pid == pid_ejecutando) {
        log_info(cpu_logger, "## (%d) - Desalojado por interrupción", pid_ejecutando);
        enviar_respuesta_interrupcion(interrupcion_actual.socket);
        interrupcion_actual.hay_interrupcion = false;
        ejecutando_proceso = false;
        limpiar_cache_de_pid(pid_ejecutando);
        limpiar_tlb_de_pid(pid_ejecutando);
        program_counter = 0;
        pid_ejecutando = -1;
    }

    pthread_mutex_unlock(&mutex_contexto_proceso);
    pthread_mutex_unlock(&mutex_interrupcion);
}


void leer_memoria(int direccion_fisica, int tamanio, int nro_pagina) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid_ejecutando);
    agregar_int_a_buffer(buffer, direccion_fisica);
    agregar_int_a_buffer(buffer, tamanio);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(LEER_MEMORIA, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(socket_memoria_fd);
    if (cod_op == RESPUESTA_LECTURA) {
        t_buffer* respuesta = recibir_buffer(socket_memoria_fd);
        char* valor_leido = extraer_string(respuesta); // debe ser de tamaño TAM_PAGINA

        agregar_a_cache(pid_ejecutando, nro_pagina, valor_leido, 0, TAM_PAGINA, false);

        log_info(cpu_logger, "PID: %d - Cache Add - Pagina: %d", pid_ejecutando, nro_pagina);
        log_info(cpu_logger, "PID: %d - Valor leído: %s", pid_ejecutando, valor_leido);

        liberar_buffer(respuesta);
        free(valor_leido);
    } else {
        log_error(cpu_logger, "Error al recibir respuesta de lectura.");
    }
}
