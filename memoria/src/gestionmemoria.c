#include <../includes/gestionmemoria.h>

t_proceso_memoria* buscar_proceso_por_pid(int pid) {
    bool buscar_proceso(void* ptr) {
        t_proceso_memoria* proceso = (t_proceso_memoria*) ptr;
        return proceso->pid == pid;
    }

    pthread_mutex_lock(&mutex_lista_procesos);
    t_proceso_memoria* proceso = list_find(lista_procesos_memoria, buscar_proceso);
    pthread_mutex_unlock(&mutex_lista_procesos);

    if (proceso != NULL) {
        return proceso;
    } else {
        log_error_seguro(memoria_logger, "No se encontró proceso con PID %d", pid);
    }

    return NULL;
}



bool hay_espacio_suficiente(int tamanio) {
    pthread_mutex_lock(&mutex_tabla_paginas);
    int paginas_necesarias = calcular_paginas_necesarias(tamanio);
    int libres = 0;
    for (int i = 0; i < TAM_MEMORIA / TAM_PAGINA; i++) {
        if (tabla_paginas[i].libre && ++libres >= paginas_necesarias) {
            pthread_mutex_unlock(&mutex_tabla_paginas);
            return true;
        }
    }
    pthread_mutex_unlock(&mutex_tabla_paginas);
    return false;
}



int calcular_paginas_necesarias(int tamanio_proceso) {
    return (tamanio_proceso + TAM_PAGINA - 1) / TAM_PAGINA;
}

void liberar_tablas_y_marcos(t_tabla_paginas* tabla, t_proceso_memoria* proceso) {

    log_debug_seguro(memoria_logger,"pase mutex para liberar tablas y marcos de proceso");
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla* entrada = list_get(tabla->entradas, i);
        sumar_acceso_tablas(proceso);
        if (entrada->es_ultimo_nivel && entrada->presente) {
            int marco = entrada->referencia.marco;
            if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                tabla_paginas[marco].libre = true;
                paginas_libres++;
                void* inicio_marco = memoria_usuario + (marco * TAM_PAGINA);
                memset(inicio_marco, 0, TAM_PAGINA);
            }
        }
        if (!entrada->es_ultimo_nivel && entrada->presente) {
            liberar_tablas_y_marcos(entrada->referencia.siguiente_tabla, proceso);
        }
        free(entrada);
    }
    list_destroy(tabla->entradas);
    free(tabla);

}

void liberar_marcos(t_tabla_paginas* tabla, t_proceso_memoria* proceso) {

    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla* entrada = list_get(tabla->entradas, i);
        sumar_acceso_tablas(proceso);
        if (entrada->es_ultimo_nivel && entrada->presente) {
            int marco = entrada->referencia.marco;
            if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                tabla_paginas[marco].libre = true;
                paginas_libres++;
                void* inicio_marco = memoria_usuario + (marco * TAM_PAGINA);
                memset(inicio_marco, 0, TAM_PAGINA);
            }
            entrada->presente = false;
            entrada->referencia.marco = -1;
        }
        if (!entrada->es_ultimo_nivel && entrada->referencia.siguiente_tabla) {
            liberar_marcos(entrada->referencia.siguiente_tabla,proceso);
        }
    }

}


bool coincide_pid(void* ptr, int pid) {
    return ((t_proceso_memoria*)ptr)->pid == pid;
}

void liberar_proceso_memoria(t_proceso_memoria* proceso, int cod_op) {
    if (proceso->tabla_raiz != NULL) {
        pthread_mutex_lock(&mutex_tabla_paginas);
        if (cod_op == FINALIZAR_PROCESO) {
            pthread_mutex_lock(&mutex_memoria_usuario);
            liberar_tablas_y_marcos(proceso->tabla_raiz, proceso);
            pthread_mutex_unlock(&mutex_memoria_usuario);
        } else {
            pthread_mutex_lock(&mutex_memoria_usuario);
            liberar_marcos(proceso->tabla_raiz, proceso);
            pthread_mutex_unlock(&mutex_memoria_usuario);
        }
        pthread_mutex_unlock(&mutex_tabla_paginas);
    }

    if (cod_op == FINALIZAR_PROCESO) {
        pthread_mutex_lock(&mutex_lista_procesos);
        bool coincide(void* ptr) {
            return coincide_pid(ptr, proceso->pid);
        }
        list_remove_by_condition(lista_procesos_memoria, coincide);
        pthread_mutex_unlock(&mutex_lista_procesos);

        // list_destroy_and_destroy_elements(proceso->instrucciones, free);
        // free(proceso->nombre_archivo_pseudocodigo);
        // free(proceso);
    }
}



int obtener_tamanio_proceso(t_proceso_memoria* proceso) {
    return proceso->paginas * TAM_PAGINA;
}


void recibir_finalizacion_proceso(int socket_kernel) {
    t_buffer* buffer = recibir_buffer(socket_kernel);
    if (buffer == NULL) {
        log_error_seguro(memoria_logger, "Error al recibir buffer de finalización de proceso.");
        return;
    }

    int pid = extraer_int(buffer);
    liberar_buffer(buffer);


    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);

    if (proceso == NULL) {
        log_warning_seguro(memoria_logger, "El proceso %d no existe en Memoria.", pid);
        int respuesta = 0;
        enviarRespuestaFinalizacionProceso(respuesta, socket_kernel);
        return;
    }

    liberar_proceso_memoria(proceso, FINALIZAR_PROCESO);
    log_info_seguro(memoria_logger,
        "## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",
        proceso->pid, proceso->accesos_tablas, proceso->instrucciones_solicitadas,
        proceso->cant_swap_out, proceso->cant_swap_in,
        proceso->lecturas_memoria, proceso->escrituras_memoria);

    list_destroy_and_destroy_elements(proceso->instrucciones, free);
    free(proceso->nombre_archivo_pseudocodigo);
    free(proceso);
    int respuesta = 1;
    enviarRespuestaFinalizacionProceso(respuesta, socket_kernel);
}


void sumar_acceso_tablas(t_proceso_memoria* proceso) {
    proceso->accesos_tablas++;
    log_debug_seguro(memoria_logger,"sume 1 acceso a tabla");
    usleep(RETARDO_MEMORIA * 1000);
}
void log_contenido_swap() {
    FILE* archivo = fopen(PATH_SWAPFILE, "rb");
    if (!archivo) {
        log_warning_seguro(memoria_logger, "No se pudo abrir swap.bin para mostrar contenido");
        return;
    }

    log_debug_seguro(memoria_logger, "Contenido actual de swap.bin:");
    int pid, paginas;
    while (fread(&pid, sizeof(int), 1, archivo) == 1 &&
           fread(&paginas, sizeof(int), 1, archivo) == 1) {
        log_debug_seguro(memoria_logger, "  PID: %d - Páginas: %d", pid, paginas);
        if (paginas <= 0 || paginas > 10) {
            log_error_seguro(memoria_logger, "Entrada inválida en swap.bin: PID %d - Páginas %d", pid, paginas);
            break;
        }

        fseek(archivo, paginas * TAM_PAGINA, SEEK_CUR);
        for (int i = 0; i < paginas; i++) {
            char preview[17] = {0};
            fread(preview, 1, 16, archivo);
            fseek(archivo, TAM_PAGINA - 16, SEEK_CUR);
            log_debug_seguro(memoria_logger, "    Página %d - Primeros bytes: %.16s", i, preview);
        }

    }

    fclose(archivo);
}

int swap_out(int pid) {
    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_warning_seguro(memoria_logger, "swap_out: Proceso %d no válido", pid);
        return 0;
    }
    if(proceso->tamanio==0){
        log_debug_seguro(memoria_logger, "swap_out: Proceso %d con tamanio 0", pid);
        return 1;
    }
    pthread_mutex_lock(&mutex_swapfile);

    FILE* archivo_swap = fopen(PATH_SWAPFILE, "ab");
    if (!archivo_swap) {
        pthread_mutex_unlock(&mutex_swapfile);
        log_error_seguro(memoria_logger, "swap_out: No se pudo abrir swap.bin");
        return 0;
    }

    fwrite(&pid, sizeof(int), 1, archivo_swap);
    fwrite(&proceso->paginas, sizeof(int), 1, archivo_swap);
    log_debug_seguro(memoria_logger, "swap_out: PID %d - Cantidad de páginas a escribir: %d", pid, proceso->paginas);

    pthread_mutex_lock(&mutex_memoria_usuario);
    void escribir_paginas(t_tabla_paginas* tabla, t_proceso_memoria* proceso) {
        for (int i = 0; i < list_size(tabla->entradas); i++) {
            t_entrada_tabla* entrada = list_get(tabla->entradas, i);
            if (!entrada) continue;

            sumar_acceso_tablas(proceso);

            if (entrada->es_ultimo_nivel && entrada->presente) {
                int marco = entrada->referencia.marco;
                void* origen = (char*)memoria_usuario + marco * TAM_PAGINA;
                fwrite(origen, TAM_PAGINA, 1, archivo_swap);


                char preview[TAM_PAGINA + 1];
                memset(preview, 0, TAM_PAGINA + 1);
                memcpy(preview, origen, TAM_PAGINA);
                //log_warning_seguro(memoria_logger, "swap_out: PID %d - Página en marco %d - Contenido: \"%s\"", pid, marco, preview);


            } else if (!entrada->es_ultimo_nivel && entrada->referencia.siguiente_tabla) {
                escribir_paginas(entrada->referencia.siguiente_tabla, proceso);
            }
        }
    }
    escribir_paginas(proceso->tabla_raiz, proceso);
    pthread_mutex_unlock(&mutex_memoria_usuario);

    fclose(archivo_swap);
    pthread_mutex_unlock(&mutex_swapfile);
    proceso->cant_swap_out++;
    log_debug_seguro(memoria_logger, "swap_out: Proceso %d swappeado con éxito", pid);
    //log_contenido_swap();

    return 1;
}

int swap_in(int pid) {
    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_warning_seguro(memoria_logger, "swap_in: Proceso %d no válido", pid);
        return 0;
    }
    if (proceso->tamanio == 0) {
        log_debug_seguro(memoria_logger, "swap_in: Proceso %d con tamaño 0", pid);
        return 1;
    }

    pthread_mutex_lock(&mutex_swapfile);

    FILE* archivo_swap = fopen(PATH_SWAPFILE, "rb");
    FILE* archivo_temp = fopen("swap_temp.bin", "wb+");
    if (!archivo_swap || !archivo_temp) {
        if (archivo_swap) fclose(archivo_swap);
        if (archivo_temp) fclose(archivo_temp);
        pthread_mutex_unlock(&mutex_swapfile);
        log_error_seguro(memoria_logger, "swap_in: Error abriendo archivos");
        return 0;
    }

    int pid_leido, cant_paginas;
    bool encontrado = false;

    while (fread(&pid_leido, sizeof(int), 1, archivo_swap) == 1) {
        if (fread(&cant_paginas, sizeof(int), 1, archivo_swap) != 1) break;

        size_t bloque_size = cant_paginas * TAM_PAGINA;

        if (pid_leido == pid) {
            encontrado = true;
            log_debug_seguro(memoria_logger, "swap_in: PID %d - Restaurando %d páginas desde swap", pid, cant_paginas);

            pthread_mutex_lock(&mutex_memoria_usuario);
            void restaurar_paginas(t_tabla_paginas* tabla, t_proceso_memoria* proceso) {
                for (int i = 0; i < list_size(tabla->entradas); i++) {
                    t_entrada_tabla* entrada = list_get(tabla->entradas, i);
                    if (!entrada) continue;
                    sumar_acceso_tablas(proceso);
                    if (entrada->es_ultimo_nivel && entrada->presente) {
                        int marco = entrada->referencia.marco;
                        void* destino = (char*)memoria_usuario + marco * TAM_PAGINA;
                        fread(destino, TAM_PAGINA, 1, archivo_swap);

                        char preview[TAM_PAGINA + 1];
                        memset(preview, 0, TAM_PAGINA + 1);
                        memcpy(preview, destino, TAM_PAGINA);
                       // log_warning_seguro(memoria_logger, "swap_in: PID %d - Página restaurada en marco %d - Contenido: \"%s\"", pid, marco, preview);



                    } else if (!entrada->es_ultimo_nivel && entrada->referencia.siguiente_tabla) {
                        restaurar_paginas(entrada->referencia.siguiente_tabla,proceso);
                    }
                }
            }
            restaurar_paginas(proceso->tabla_raiz, proceso);
            pthread_mutex_unlock(&mutex_memoria_usuario);
        } else {
            fwrite(&pid_leido, sizeof(int), 1, archivo_temp);
            fwrite(&cant_paginas, sizeof(int), 1, archivo_temp);

            char* buffer = malloc(bloque_size);
            fread(buffer, 1, bloque_size, archivo_swap);
            fwrite(buffer, 1, bloque_size, archivo_temp);
            free(buffer);
        }
    }

    fclose(archivo_swap);
    fclose(archivo_temp);

    if (!encontrado) {
        remove("swap_temp.bin");
        pthread_mutex_unlock(&mutex_swapfile);
        log_warning_seguro(memoria_logger, "swap_in: No se encontró entrada para PID %d en swap.bin", pid);
        return 0;
    }

    // Reemplazo atómico del archivo swap
    if (remove(PATH_SWAPFILE) != 0) {
        log_error_seguro(memoria_logger, "swap_in: Error al eliminar swap.bin");
        pthread_mutex_unlock(&mutex_swapfile);
        return 0;
    }

    if (rename("swap_temp.bin", PATH_SWAPFILE) != 0) {
        log_error_seguro(memoria_logger, "swap_in: Error al renombrar archivo temporal");
        pthread_mutex_unlock(&mutex_swapfile);
        return 0;
    }

    pthread_mutex_unlock(&mutex_swapfile);

    proceso->cant_swap_in++;
    log_debug_seguro(memoria_logger, "swap_in: Proceso %d restaurado con éxito desde swap", pid);
    return 1;
}

void destruir_cpu(void* ptr) {
    t_cpu_conectada* cpu = (t_cpu_conectada*) ptr;
    if(cpu->nombre_cpu!=NULL)
    free(cpu->nombre_cpu);
    free(cpu);
}

void liberar_recursos() {

    list_destroy_and_destroy_elements(lista_procesos_memoria, free);
    list_destroy_and_destroy_elements(lista_cpus, destruir_cpu);



    config_destroy(memoria_config);
    log_destroy(memoria_logger);
    log_destroy(memoria_log_debug);


    free(tabla_paginas);
    free(memoria_usuario);


    pthread_mutex_destroy(&mutex_swapfile);
    pthread_mutex_destroy(&mutex_lista_cpus);
    pthread_mutex_destroy(&mutex_lista_procesos);
    pthread_mutex_destroy(&mutex_tabla_paginas);
    pthread_mutex_destroy(&mutex_memoria_usuario);
    pthread_mutex_destroy(&mutex_swap_offset);
    pthread_mutex_destroy(&mutex_lista_indices_swap);
}


void realizar_memory_dump(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) {
        log_error_seguro(memoria_logger, "Error al recibir buffer.");
        enviar_respuesta_memory_dump(0, socket);
        return;
    }

    int pid = extraer_int(buffer);
    liberar_buffer(buffer);
    log_info_seguro(memoria_logger, "## PID: %d - Memory Dump solicitado", pid);
    char path_archivo[256];
    time_t ahora = time(NULL);
    struct tm* tiempo = localtime(&ahora);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tiempo);
    sprintf(path_archivo, "%s/%d-%s.dmp", DUMP_PATH, pid, timestamp);

    FILE* archivo = fopen(path_archivo, "wb");
    if (!archivo) {
        log_error_seguro(memoria_logger, "No se pudo crear el dump.");
        enviar_respuesta_memory_dump(0, socket);
        return;
    }

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        fclose(archivo);
        enviar_respuesta_memory_dump(0, socket);
        return;
    }

    pthread_mutex_lock(&mutex_tabla_paginas);
    pthread_mutex_lock(&mutex_memoria_usuario);

    void escribir_paginas(t_tabla_paginas* tabla, t_proceso_memoria* proceso) {
        for (int i = 0; i < list_size(tabla->entradas); i++) {
            t_entrada_tabla* entrada = list_get(tabla->entradas, i);
            sumar_acceso_tablas(proceso);
            if (entrada && entrada->presente && entrada->es_ultimo_nivel) {
                int marco = entrada->referencia.marco;
                if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                    void* contenido = (char*)memoria_usuario + (marco * TAM_PAGINA);
                    //log_warning_seguro(memoria_logger,"pid %d: contenido de pagina:%s",proceso->pid, contenido);
                    fwrite(contenido, TAM_PAGINA, 1, archivo);
                }
            } else if (entrada && entrada->referencia.siguiente_tabla) {
                escribir_paginas(entrada->referencia.siguiente_tabla,proceso);
            }
        }
    }

    escribir_paginas(proceso->tabla_raiz,proceso);

    pthread_mutex_unlock(&mutex_memoria_usuario);
    pthread_mutex_unlock(&mutex_tabla_paginas);
    fclose(archivo);
    enviar_respuesta_memory_dump(1, socket);
}



void enviar_respuesta_memory_dump(int resultado, int socket) {
    t_buffer* buffer = crear_buffer();

    agregar_int_a_buffer(buffer, resultado);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RESPUESTA_MEMORY_DUMP, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}
void asignar_marcos_a_proceso(t_tabla_paginas* tabla, int* paginas_asignadas, int paginas_necesarias, t_proceso_memoria* proceso) {

    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla* entrada = list_get(tabla->entradas, i);
        sumar_acceso_tablas(proceso);
        if (entrada->es_ultimo_nivel) {
            if (!entrada->presente && *paginas_asignadas < paginas_necesarias) {
                for (int j = 0; j < TAM_MEMORIA / TAM_PAGINA; j++) {
                    if (tabla_paginas[j].libre) {
                        tabla_paginas[j].libre = false;
                        entrada->referencia.marco = j;
                        entrada->presente = true;
                        (*paginas_asignadas)++;
                        paginas_libres--;
                        break;
                    }
                }
            }
        } else if (entrada->presente && entrada->referencia.siguiente_tabla != NULL) {
            asignar_marcos_a_proceso(entrada->referencia.siguiente_tabla, paginas_asignadas, paginas_necesarias, proceso);
        }
        if (*paginas_asignadas >= paginas_necesarias) break;
    }

}

