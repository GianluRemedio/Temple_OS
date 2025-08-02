#include "../includes/ejecutar_proceso.h"

void* ejecutar_proceso(void* argumentos){
    int* args = (int*) argumentos;
    int pid = args[0];
    int pc = args[1];
    free(args);
    bool seguir = true;

    while (true) {
        if (!seguir) break;

        log_info_seguro(cpu_logger, "## PID: %d - FETCH - Program Counter: %d", pid, pc);

        pthread_mutex_lock(&mutex_hablar_con_memoria);
        fetch_instruccion(pid, pc);
        int cod_op = recibir_operacion(socket_memoria_fd);

        if (cod_op != FETCH_INSTRUCCION_RESPUESTA) {
            pthread_mutex_unlock(&mutex_hablar_con_memoria);
            log_error_seguro(cpu_logger, "Error al recibir la instrucción de Memoria. Código de operación: %d", cod_op);

            seguir = false;

            break;
        }

        char* instruccion = recibir_instruccion();
        pthread_mutex_unlock(&mutex_hablar_con_memoria);
        if (!instruccion) {
            log_error_seguro(cpu_logger, "No se pudo recibir la instrucción.");
            seguir = false;
            break;
        }

        char* operacion = leer_palabra(instruccion, 0);
        if (!operacion) {
            log_error_seguro(cpu_logger, "No se pudo leer la operación.");
            free(instruccion);
            seguir = false;
            break;
        }



        if (strcmp(operacion, "NOOP") == 0) {
            // No hacer nada
            log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s ", pid, operacion);

        } else if (strcmp(operacion, "GOTO") == 0) {
            char* nuevo_pc_str = leer_palabra(instruccion, 1);
            if (nuevo_pc_str) {
                int nuevo_pc = atoi(nuevo_pc_str);
                log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s - %d ", pid, operacion, nuevo_pc);
                pc = nuevo_pc;
                // log_info_seguro(cpu_logger, "Cambiando PC a %d", pc);
                free(nuevo_pc_str);
            } else {
                log_error_seguro(cpu_logger, "No se pudo leer el nuevo PC.");
            }

            free(operacion);
            free(instruccion);
            checkear_interrupcion(pid, pc, &seguir);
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
                char* contenido;
                log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s - %d - %d ", pid, operacion, direccion_logica, tamanio);
                if (ENTRADAS_CACHE == 0 || cache == NULL) {
                     int direccion_fisica = traducir_direccion_logica(direccion_logica, pid);
                    if (direccion_fisica != -1) {
                        leer_memoria(direccion_fisica,tamanio,nro_pagina,pid);
                    } else {
                        log_error_seguro(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                    }
                }
                else if ((contenido = buscar_en_cache(pid, nro_pagina))!=NULL) {
                    log_info_seguro(cpu_logger, "PID: %d - Cache Hit - Pagina: %d", pid, nro_pagina);
                    usleep(RETARDO_CACHE*1000);
                    if (offset + tamanio > TAM_PAGINA) {
                        log_error_seguro(cpu_logger, "Lectura fuera de los límites de la página: offset=%d, tamanio=%d, TAM_PAGINA=%d", offset, tamanio, TAM_PAGINA);
                        tamanio = TAM_PAGINA - offset;
                    }
                    char* valor_leido = strndup(contenido + offset, tamanio);

                    //log_info_seguro(cpu_logger, "PID: %d - accion:  %s - Valor: %s", pid, operacion, );
                    //log_info_seguro(cpu_logger, "PID: %d - Valor leído: %s", pid, valor_leido);
                    free(valor_leido);
                } else {
                    log_info_seguro(cpu_logger, "PID: %d - Cache Miss - Pagina: %d", pid, nro_pagina);
                    int direccion_fisica = traducir_direccion_logica(direccion_logica, pid);
                    if (direccion_fisica != -1) {
                        leer_memoria(direccion_fisica,tamanio,nro_pagina,pid);
                    } else {
                        log_error_seguro(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                    }
                }
            } else {
                log_error_seguro(cpu_logger, "Error al leer parámetros de READ.");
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
                int longitud = strlen(valor);
                log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s - %d - %s  ", pid, operacion, direccion_logica, valor);
                char* contenido;
                if (ENTRADAS_CACHE == 0 || cache == NULL) {
                    escribir_directamente_en_memoria(pid, direccion_logica, valor);
                }

                else if ((contenido = buscar_en_cache(pid, nro_pagina))!=NULL) {
                    log_info_seguro(cpu_logger, "PID: %d - Cache Hit - Pagina: %d", pid, nro_pagina);
                    usleep(RETARDO_CACHE*1000);
                    agregar_a_cache(pid, nro_pagina, valor, offset, longitud, true);
                } else {
                    log_info_seguro(cpu_logger, "PID: %d - Cache Miss - Pagina: %d", pid, nro_pagina);
                    int direccion_fisica = traducir_direccion_logica(direccion_logica, pid);
                    if (direccion_fisica != -1) {
                        leer_memoria(direccion_fisica - offset, TAM_PAGINA, nro_pagina, pid); // leer página completa
                        agregar_a_cache(pid, nro_pagina, valor, offset, longitud, true);
                    } else {
                        log_error_seguro(cpu_logger, "No se pudo traducir la dirección lógica %d", direccion_logica);
                    }
                }

               // log_info_seguro(cpu_logger, "PID: %d - WRITE - Dir. Lógica: %d - Valor: %s", pid, direccion_logica, valor);
            } else {
                log_error_seguro(cpu_logger, "Error al leer parámetros de WRITE.");
            }
            free(direccion_str);
            free(valor);
        }

         else if (strcmp(operacion, "DUMP_MEMORY") == 0) {
            limpiar_cache_de_pid(pid);
            limpiar_tlb_de_pid(pid);
            enviar_syscall_dump_kernel(pid,pc+1);
            pthread_mutex_lock(&mutex_interrupcion);
            seguir = false;
            interrupcion_actual.hay_interrupcion=false;
            interrupcion_actual.pid=-1;
            interrupcion_actual.socket=-1;
            pthread_mutex_unlock(&mutex_interrupcion);
            log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s", pid, operacion);
        } else if (strcmp(operacion, "INIT_PROC") == 0) {
            char* nombre_archivo = leer_palabra(instruccion, 1);
            char* tamanio_str = leer_palabra(instruccion, 2);
            if (nombre_archivo && tamanio_str) {
                int tamanio = atoi(tamanio_str);
                enviar_syscall_iniciar_proceso_a_kernel(pid, nombre_archivo, tamanio);
                log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s - %s - %d", pid, operacion,nombre_archivo, tamanio);
            } else {
                log_error_seguro(cpu_logger, "Error al leer parámetros de INIT_PROC.");
            }
            free(nombre_archivo);
            free(tamanio_str);

        } else if (strcmp(operacion, "IO") == 0) {
            char* dispositivo = leer_palabra(instruccion, 1);
            char* tiempo_str = leer_palabra(instruccion, 2);
            if (dispositivo && tiempo_str) {
                int tiempo = atoi(tiempo_str);
                log_debug_seguro(cpu_logger, "Esperando I/O en dispositivo %s durante %d ms", dispositivo, tiempo);

                limpiar_cache_de_pid(pid);
                limpiar_tlb_de_pid(pid);
                pthread_mutex_lock(&mutex_interrupcion);
                seguir = false;
                interrupcion_actual.hay_interrupcion=false;
                interrupcion_actual.pid=-1;
                interrupcion_actual.socket=-1;
                pthread_mutex_unlock(&mutex_interrupcion);
                enviar_syscall_de_io_a_kernel(pid, pc+1, dispositivo, tiempo);
                log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s - %s, %d", pid, operacion, dispositivo, tiempo);
                free(operacion);
                free(instruccion);
                free(dispositivo);
                free(tiempo_str);
                break;
            } else {
                log_error_seguro(cpu_logger, "Error al leer parámetros de IO.");
            }
            free(dispositivo);
            free(tiempo_str);

        } else if (strcmp(operacion, "EXIT") == 0) {
            log_debug_seguro(cpu_logger, "Proceso %d finalizado.", pid);
            limpiar_cache_de_pid(pid);
            limpiar_tlb_de_pid(pid);
            pthread_mutex_lock(&mutex_interrupcion);
            seguir = false;
            interrupcion_actual.hay_interrupcion=false;
            interrupcion_actual.pid=-1;
            interrupcion_actual.socket=-1;
            pthread_mutex_unlock(&mutex_interrupcion);
            log_debug_seguro(cpu_logger,"termine de cambiar las cosas para frenar la ejecucion de pid y que no se produzca interrupcion");
            enviar_syscall_de_finalizacion_proceso_a_kernel(pid);
            log_info_seguro(cpu_logger, "## PID: %d - Ejecutando: %s  ", pid, operacion);
            free(operacion);
            free(instruccion);
            break;
        } else {
            log_error_seguro(cpu_logger, "Instrucción desconocida: %s", operacion);
        }

        free(operacion);
        free(instruccion);
        log_debug_seguro(cpu_logger,"aumento pc y checkeo interrupciones");
        //TODO: VER SI EN REALIDAD HAY QUE HACER PRIMERO CHECKEAR INTERRUPCION PASANDOLE PC+1 Y DESPUES HACER EL PC++, O SI DEJARLO ASI
        pc++;
        checkear_interrupcion(pid, pc, &seguir);


        if (!seguir) break;



    }

    pthread_mutex_lock(&mutex_hilo_ejecutar);
    hilo_ejecutar_activo = false;
    pthread_mutex_unlock(&mutex_hilo_ejecutar);

    return NULL;
free(args);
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
void checkear_interrupcion(int pid, int pc, bool* seguir) {
    pthread_mutex_lock(&mutex_interrupcion);


    if (interrupcion_actual.hay_interrupcion && interrupcion_actual.pid == pid) {
        log_debug_seguro(cpu_logger, "## (%d) - Desalojado por interrupción", pid);
        interrupcion_actual.hay_interrupcion = false;
        *seguir = false;
        limpiar_cache_de_pid(pid);
        limpiar_tlb_de_pid(pid);
        enviar_respuesta_interrupcion(interrupcion_actual.socket, pid, pc);
    }
    else{
        interrupcion_actual.hay_interrupcion=false;
        interrupcion_actual.socket = -1;
        interrupcion_actual.pid = -1;
    }
    pthread_mutex_unlock(&mutex_interrupcion);
}

void leer_memoria(int direccion_fisica, int tamanio, int nro_pagina, int pid){
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, direccion_fisica);
    agregar_int_a_buffer(buffer, tamanio);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(LEER_MEMORIA, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(socket_memoria_fd);
    if (cod_op == RESPUESTA_LECTURA) {
        t_buffer* respuesta = recibir_buffer(socket_memoria_fd);
        if (!respuesta) {
            log_error_seguro(cpu_logger, "Error al recibir buffer de lectura.");
            return;
        }

        char* valor_leido = extraer_string(respuesta); // debe ser de tamaño TAM_PAGINA
        liberar_buffer(respuesta);
        if (valor_leido == NULL) {
            log_error_seguro(cpu_logger, "Valor leído es NULL");
            liberar_buffer(respuesta);
            return;
        }

        if (memchr(valor_leido, '\0', tamanio) == NULL) {
            log_debug_seguro(cpu_logger, "Valor leído sin terminador nulo, se agregará manualmente");

            // Asegurate de tener espacio para agregar el '\0'
            char* nuevo_valor = realloc(valor_leido, tamanio + 1);
            if (nuevo_valor == NULL) {
                log_error_seguro(cpu_logger, "Fallo al realocar memoria para agregar terminador nulo");
                liberar_buffer(respuesta);
                free(valor_leido);
                return;
            }

            nuevo_valor[tamanio] = '\0';
            valor_leido = nuevo_valor;
        }


        log_info_seguro(cpu_logger, "PID: %d - accion: LEER - Dirección Física: %d - valor: %s", pid, direccion_fisica, valor_leido);
        if (ENTRADAS_CACHE > 0 && cache != NULL) {
            agregar_a_cache(pid, nro_pagina, valor_leido, 0, strlen(valor_leido), false);
            log_info_seguro(cpu_logger, "PID: %d - Cache Add - Pagina: %d", pid, nro_pagina);
        }



        //log_info_seguro(cpu_logger, "PID: %d - Valor leído: %s", pid, valor_leido);

        free(valor_leido);
    } else {
        log_error_seguro(cpu_logger, "Error al recibir respuesta de lectura.");
    }
}