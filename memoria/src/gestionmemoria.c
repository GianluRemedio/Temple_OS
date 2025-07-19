#include <../includes/gestionmemoria.h>

// (tamanio % TAM_PAGINA != 0 ? 1 : 0); que hace eso?
//
//tamanio % TAM_PAGINA calcula el residuo cuando tamanio se divide por TAM_PAGINA.
//Si el residuo no es 0, significa que el proceso no ocupa un número exacto de páginas.
//Entonces, ? 1 : 0 agrega una página adicional para cubrir los datos restantes.
//Ejemplo: Supongamos que TAM_PAGINA = 64 y queremos asignar tamanio = 130 bytes.
//130 / 64 = 2 páginas completas.
//130 % 64 = 2 bytes sobrantes.
//Como sobra espacio, necesitamos una tercera página.
// Por eso esta expresión garantiza que siempre reservas la cantidad correcta de páginas.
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
    int paginas_necesarias = calcular_paginas_necesarias(tamanio);
    int libres = 0;

    for (int i = 0; i < TAM_MEMORIA / TAM_PAGINA; i++) {
        if (tabla_paginas[i].libre && ++libres >= paginas_necesarias) {
            return true;
        }
    }
    return false;
}

float porcentaje_memoria_ocupada() {
    int paginas_ocupadas = 0;
    int total_paginas = TAM_MEMORIA / TAM_PAGINA;

    for (int i = 0; i < total_paginas; i++) {
        if (!tabla_paginas[i].libre) {
            paginas_ocupadas++;
        }
    }

    return (float) paginas_ocupadas / total_paginas * 100;
}


int calcular_paginas_necesarias(int tamanio_proceso) {
    return (tamanio_proceso + TAM_PAGINA - 1) / TAM_PAGINA;
}
void liberar_tablas_y_marcos(t_tabla_paginas* tabla) {


    log_debug_seguro(memoria_logger,"pase mutex para liberar tablas y marcos de proceso");
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla* entrada = list_get(tabla->entradas, i);

        if (entrada->es_ultimo_nivel && entrada->presente) {
            int marco = entrada->referencia.marco;
            if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                tabla_paginas[marco].libre = true;
                paginas_libres++;
            }
        }

        if (!entrada->es_ultimo_nivel && entrada->presente) {
            liberar_tablas_y_marcos(entrada->referencia.siguiente_tabla);
        }

        free(entrada);
    }

    list_destroy(tabla->entradas);
    free(tabla);


}

void liberar_marcos(t_tabla_paginas* tabla) {
    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla* entrada = list_get(tabla->entradas, i);

        if (entrada->es_ultimo_nivel && entrada->presente) {
            int marco = entrada->referencia.marco;
            if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                tabla_paginas[marco].libre = true;
                paginas_libres++;
            }
            entrada->presente = false;
            entrada->referencia.marco = -1;
        }

        if (!entrada->es_ultimo_nivel && entrada->referencia.siguiente_tabla) {
            liberar_marcos(entrada->referencia.siguiente_tabla);
        }
    }
}

void liberar_proceso_memoria(t_proceso_memoria* proceso, int cod_op) {
    if (proceso->tabla_raiz != NULL) {
        pthread_mutex_lock(&mutex_tabla_paginas);

        if (cod_op == FINALIZAR_PROCESO) {
            liberar_tablas_y_marcos(proceso->tabla_raiz);  // libera todo
        } else {
            liberar_marcos(proceso->tabla_raiz);  // solo libera marcos
        }

        pthread_mutex_unlock(&mutex_tabla_paginas);
    }

    if (cod_op == FINALIZAR_PROCESO) {
        //log_info_seguro(memoria_logger, "Proceso %d eliminado y memoria liberada.", proceso->pid);

        pthread_mutex_lock(&mutex_lista_procesos);
        log_debug_seguro(memoria_logger,"pase mutex para finalizar proceso");
        list_destroy_and_destroy_elements(proceso->instrucciones, free);
        pthread_mutex_unlock(&mutex_lista_procesos);

        free(proceso->nombre_archivo_pseudocodigo);
        free(proceso);
    } else {
        //log_info_seguro(memoria_logger, "Proceso %d swapeado y marcos liberados.", proceso->pid);
        // No se libera la estructura del proceso
    }
}


int obtener_tamanio_proceso(t_proceso_memoria* proceso) {
    return proceso->paginas * TAM_PAGINA;
}
/*
void mostrar_barra_memoria() {
    int total_barras = 20;
    float porcentaje = porcentaje_memoria_ocupada();
    int barras_ocupadas = (porcentaje / 100.0) * total_barras;

    printf("Memoria: [");
    for (int i = 0; i < total_barras; i++) {
        printf(i < barras_ocupadas ? "█" : "-");
    }
    printf("] %.2f%% ocupada\n", porcentaje);
}
*/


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
        log_warning(memoria_logger, "El proceso %d no existe en Memoria.", pid);
        int respuesta = 0;
        enviarRespuestaFinalizacionProceso(respuesta, socket_kernel);
        return;
    }
    log_info_seguro(memoria_logger,"## PID: %d - Proceso Destruido - Métricas - Acc.T.Pag: %d; Inst.Sol.: %d; SWAP: %d; Mem.Prin.: %d; Lec.Mem.: %d; Esc.Mem.: %d",proceso->pid,proceso->accesos_tablas,proceso->instrucciones_solicitadas,proceso->cant_swap_out, proceso->cant_swap_in,proceso->lecturas_memoria ,proceso->escrituras_memoria);


    liberar_proceso_memoria(proceso, FINALIZAR_PROCESO);

    int respuesta = 1;
    enviarRespuestaFinalizacionProceso(respuesta, socket_kernel);
    //mostrar_barra_memoria();
}

void sumar_acceso_tablas(t_proceso_memoria* proceso) {
    proceso->accesos_tablas++;
    usleep(RETARDO_MEMORIA * 1000);
}

int swap_out(int pid) {
    log_info_seguro(memoria_logger, "PID: %d - Iniciando Swap OUT", pid);

    FILE* swapfile = fopen(PATH_SWAPFILE, "ab+");
    if (!swapfile) {
        log_error_seguro(memoria_logger, "Error al abrir swapfile.bin");
        return 0;
    }

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error_seguro(memoria_logger, "Proceso %d no encontrado", pid);
        fclose(swapfile);
        return 0;
    }

    int paginas_escritas = 0;

    pthread_mutex_lock(&mutex_swap_offset);
    int offset = paginas_totales_en_swap * TAM_PAGINA;
    pthread_mutex_unlock(&mutex_swap_offset);

    void escribir_paginas(t_tabla_paginas* tabla) {
        for (int i = 0; i < list_size(tabla->entradas); i++) {
            t_entrada_tabla* entrada = list_get(tabla->entradas, i);
            if (!entrada || !entrada->presente) continue;

            if (entrada->es_ultimo_nivel) {
                int marco = entrada->referencia.marco;
                if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                    void* contenido = memoria_usuario + (marco * TAM_PAGINA);
                    long offset_pagina = offset + paginas_escritas * TAM_PAGINA;
                    fseek(swapfile, offset_pagina, SEEK_SET);
                    fwrite(contenido, TAM_PAGINA, 1, swapfile);

                    log_debug_seguro(memoria_logger, "PID: %d - Página %d escrita en offset %ld - Contenido: %.20s",
                              pid, paginas_escritas, offset_pagina, (char*)contenido);

                    tabla_paginas[marco].libre = true;
                    paginas_libres++;
                    entrada->presente = false;
                    entrada->referencia.marco = -1;
                    paginas_escritas++;
                }
            } else if (entrada->referencia.siguiente_tabla) {
                escribir_paginas(entrada->referencia.siguiente_tabla);
            }
        }
    }

    pthread_mutex_lock(&mutex_tabla_paginas);
    escribir_paginas(proceso->tabla_raiz);
    pthread_mutex_unlock(&mutex_tabla_paginas);

    pthread_mutex_lock(&mutex_swap_offset);
    paginas_totales_en_swap += paginas_escritas;
    pthread_mutex_unlock(&mutex_swap_offset);

    t_swap_index* index = malloc(sizeof(t_swap_index));
    index->pid = pid;
    index->offset = offset;
    index->cantidad_paginas = paginas_escritas;

    pthread_mutex_lock(&mutex_lista_indices_swap);
    list_add(lista_indices_swap, index);
    pthread_mutex_unlock(&mutex_lista_indices_swap);

    proceso->cant_swap_out++;
    liberar_proceso_memoria(proceso, SUSPENDER_PROCESO);

    fclose(swapfile);
    log_info_seguro(memoria_logger, "PID: %d - Swap OUT exitoso. Páginas guardadas: %d", pid, paginas_escritas);
    return 1;
}


int swap_in(int pid) {
    log_info_seguro(memoria_logger, "PID: %d - Iniciando Swap IN", pid);

    FILE* swapfile = fopen(PATH_SWAPFILE, "rb");
    if (!swapfile) {
        log_error_seguro(memoria_logger, "Error al abrir swapfile.bin");
        return 0;
    }

    t_swap_index* index = buscar_index_swap(pid);
    if (!index) {
        log_error_seguro(memoria_logger, "No se encontró índice de SWAP para PID %d", pid);
        fclose(swapfile);
        return 0;
    }

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error_seguro(memoria_logger, "Proceso %d no está en memoria", pid);
        fclose(swapfile);
        return 0;
    }

    fseek(swapfile, index->offset, SEEK_SET);
    int paginas_restauradas = 0;

    void restaurar_paginas(t_tabla_paginas* tabla) {
        for (int i = 0; i < list_size(tabla->entradas); i++) {
            if (paginas_restauradas >= index->cantidad_paginas) return;

            t_entrada_tabla* entrada = list_get(tabla->entradas, i);
            if (!entrada) continue;

            if (entrada->es_ultimo_nivel && !entrada->presente) {
                int marco = -1;
                for (int j = 0; j < TAM_MEMORIA / TAM_PAGINA; j++) {
                    if (tabla_paginas[j].libre) {
                        marco = j;
                        tabla_paginas[j].libre = false;
                        paginas_libres--;
                        break;
                    }
                }

                if (marco == -1) {
                    log_error_seguro(memoria_logger, "No hay marcos libres para restaurar página %d del PID %d", paginas_restauradas, pid);
                    return;
                }

                void* destino = memoria_usuario + (marco * TAM_PAGINA);
                memset(destino, 0, TAM_PAGINA);

                if (fread(destino, TAM_PAGINA, 1, swapfile) != 1) {
                    log_error_seguro(memoria_logger, "Error al leer página %d desde SWAP para PID %d", paginas_restauradas, pid);
                    tabla_paginas[marco].libre = true;
                    paginas_libres++;
                    return;
                }

                entrada->referencia.marco = marco;
                entrada->presente = true;

                log_debug_seguro(memoria_logger, "PID: %d - Página %d restaurada en marco %d", pid, paginas_restauradas, marco);
                log_debug_seguro(memoria_logger, "PID: %d - Contenido restaurado: %.20s", pid, (char*)destino);

                paginas_restauradas++;
            } else if (!entrada->es_ultimo_nivel && entrada->referencia.siguiente_tabla) {
                restaurar_paginas(entrada->referencia.siguiente_tabla);
            }
        }
    }

    pthread_mutex_lock(&mutex_tabla_paginas);
    restaurar_paginas(proceso->tabla_raiz);
    pthread_mutex_unlock(&mutex_tabla_paginas);

    fclose(swapfile);

    if (paginas_restauradas < index->cantidad_paginas) {
        log_warning(memoria_logger, "PID: %d - Swap IN incompleto. Restauradas: %d / Esperadas: %d",
                    pid, paginas_restauradas, index->cantidad_paginas);
        return 0;
    }

    eliminar_index_swap(pid);
    proceso->cant_swap_in++;

    log_info_seguro(memoria_logger, "PID: %d - Swap IN exitoso. Páginas restauradas: %d", pid, paginas_restauradas);
    return 1;
}




void liberar_recursos(){
    list_destroy_and_destroy_elements(lista_procesos_memoria, free);
    list_destroy_and_destroy_elements(lista_cpus, free);
    list_destroy_and_destroy_elements(lista_indices_swap, free);

    //list_destroy(lista_tablas_paginas);
    config_destroy(memoria_config);
    log_destroy(memoria_logger);
    log_destroy(memoria_log_debug);
    free(tabla_paginas);
    pthread_mutex_destroy(&mutex_swapfile);
    pthread_mutex_destroy(&mutex_lista_cpus);

}


t_swap_index* buscar_index_swap(int pid) {
    bool coincide(void* ptr) {
        return ((t_swap_index*)ptr)->pid == pid;
    }
    pthread_mutex_lock(&mutex_lista_indices_swap);
    t_swap_index* index = list_find(lista_indices_swap, coincide);
    pthread_mutex_unlock(&mutex_lista_indices_swap);
    if(index!=NULL){
        return index;
    }
    else{
        exit(EXIT_FAILURE);
    }
}

void eliminar_index_swap(int pid) {
    bool coincide(void* ptr) {
        return ((t_swap_index*)ptr)->pid == pid;
    }

    pthread_mutex_lock(&mutex_lista_indices_swap);
    t_swap_index* index = list_remove_by_condition(lista_indices_swap, coincide);
    pthread_mutex_unlock(&mutex_lista_indices_swap);

    if (index != NULL) {
        free(index);
        log_info_seguro(memoria_logger, "Índice de SWAP eliminado para PID %d", pid);
    } else {
        log_warning(memoria_logger, "No se encontró índice de SWAP para eliminar del PID %d", pid);
    }
}


void realizar_memory_dump(int socket) {
    
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) {
        log_error_seguro(memoria_logger, "Error al recibir buffer.");
        enviar_respuesta_memory_dump(0, socket);
        return;
    }

    int pid = extraer_int(buffer);
    log_info_seguro(memoria_logger, "## PID: %d - Memory Dump solicitado", pid);
    liberar_buffer(buffer);

    if (DUMP_PATH == NULL) {
        log_error_seguro(memoria_logger, "DUMP_PATH no está definido.");
        enviar_respuesta_memory_dump(0, socket);
        return;
    }

    // Crear nombre del archivo con timestamp
    time_t ahora = time(NULL);
    struct tm* tiempo = localtime(&ahora);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d_%H%M%S", tiempo);

    char path_archivo[256];
    sprintf(path_archivo, "%s/%d-%s.dmp", DUMP_PATH, pid, timestamp);

    FILE* archivo = fopen(path_archivo, "wb");
    if (!archivo) {
        log_error_seguro(memoria_logger, "No se pudo crear el dump.");
        enviar_respuesta_memory_dump(0, socket);
        return;
    }

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (proceso) {
        void escribir_paginas(t_tabla_paginas* tabla) {
            for (int i = 0; i < list_size(tabla->entradas); i++) {
                t_entrada_tabla* entrada = list_get(tabla->entradas, i);
                if (entrada->presente) {
                    if (entrada->es_ultimo_nivel) {
                        int marco = entrada->referencia.marco;
                        if (marco >= 0 && marco < TAM_MEMORIA / TAM_PAGINA) {
                            void* contenido = memoria_usuario + (marco * TAM_PAGINA);
                            if (fwrite(contenido, TAM_PAGINA, 1, archivo) != 1) {
                                log_error_seguro(memoria_logger, "Error al escribir página %d en dump para PID %d", i, pid);
                                fclose(archivo);
                                enviar_respuesta_memory_dump(0, socket);
                                return;
                            }
                            log_debug_seguro(memoria_logger, "PID: %d - Página %d volcada al dump", pid, i);
                        }
                    } else {
                        escribir_paginas(entrada->referencia.siguiente_tabla);
                    }
                }
            }
        }

        escribir_paginas(proceso->tabla_raiz);
    } else {
        t_swap_index* index = buscar_index_swap(pid);
        if (!index) {
            fclose(archivo);
            log_warning(memoria_logger, "PID %d no está en RAM ni en SWAP.", pid);
            enviar_respuesta_memory_dump(0, socket);
            return;
        }

        FILE* swapfile = fopen(PATH_SWAPFILE, "rb");
        if (!swapfile) {
            fclose(archivo);
            log_error_seguro(memoria_logger, "No se pudo abrir el archivo SWAP.");
            enviar_respuesta_memory_dump(0, socket);
            return;
        }

        fseek(swapfile, index->offset, SEEK_SET);
        char buffer_pagina[TAM_PAGINA];

        for (int i = 0; i < index->cantidad_paginas; i++) {
            if (fread(buffer_pagina, TAM_PAGINA, 1, swapfile) != 1) {
                log_error_seguro(memoria_logger, "Error al leer página %d desde SWAP para PID %d", i, pid);
                fclose(swapfile);
                fclose(archivo);
                enviar_respuesta_memory_dump(0, socket);
                return;
            }

            if (fwrite(buffer_pagina, TAM_PAGINA, 1, archivo) != 1) {
                log_error_seguro(memoria_logger, "Error al escribir página %d en dump para PID %d", i, pid);
                fclose(swapfile);
                fclose(archivo);
                enviar_respuesta_memory_dump(0, socket);
                return;
            }

            log_debug_seguro(memoria_logger, "PID: %d - Página %d volcada desde SWAP al dump", pid, i);
        }

        fclose(swapfile);
    }

    fclose(archivo);
    log_info_seguro(memoria_logger, "Dump de memoria generado: %s", path_archivo);
    enviar_respuesta_memory_dump(1, socket);
}


void enviar_respuesta_memory_dump(int resultado, int socket) {
    t_buffer* buffer = crear_buffer();

    agregar_int_a_buffer(buffer, respuesta);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RESPUESTA_MEMORY_DUMP, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}
void asignar_marcos_a_proceso(t_tabla_paginas* tabla, int* paginas_asignadas, int paginas_necesarias) {
    log_debug_seguro(memoria_logger, "Asignando marcos: asignadas=%d / necesarias=%d", *paginas_asignadas, paginas_necesarias);


    if (!tabla || !tabla->entradas) {
        log_error_seguro(memoria_logger, "Tabla de páginas o lista de entradas nula. tabla=%p", (void*)tabla);



        return;
    }

    for (int i = 0; i < list_size(tabla->entradas); i++) {
        t_entrada_tabla* entrada = list_get(tabla->entradas, i);
        if (!entrada) {
            log_warning(memoria_logger, "Entrada nula en índice %d", i);
            continue;
        }

        log_debug_seguro(memoria_logger,
                  "Entrada %d - es_ultimo_nivel: %d, presente: %d, marco: %d, siguiente_tabla: %p",
                  i,
                  entrada->es_ultimo_nivel,
                  entrada->presente,
                  entrada->es_ultimo_nivel ? entrada->referencia.marco : -1,
                  (void*)(!entrada->es_ultimo_nivel ? entrada->referencia.siguiente_tabla : NULL));

        if (entrada->es_ultimo_nivel) {
            if (!entrada->presente && *paginas_asignadas < paginas_necesarias) {
                for (int j = 0; j < TAM_MEMORIA / TAM_PAGINA; j++) {
                    if (tabla_paginas[j].libre) {
                        tabla_paginas[j].libre = false;
                        entrada->referencia.marco = j;
                        entrada->presente = true;
                        (*paginas_asignadas)++;
                        paginas_libres--;
                        log_info_seguro(memoria_logger, "Asignado marco %d a entrada %d (total asignadas: %d)", j, i, *paginas_asignadas);
                        break;
                    }
                }
            }
        } else {
            if (entrada->presente) {
                if (entrada->referencia.siguiente_tabla != NULL) {
                    log_debug_seguro(memoria_logger, "Recorriendo subtabla desde entrada %d", entrada->numero_entrada);

                    asignar_marcos_a_proceso(entrada->referencia.siguiente_tabla, paginas_asignadas, paginas_necesarias);
                } else {
                    log_error_seguro(memoria_logger, "Entrada intermedia presente pero sin subtabla en índice %d", i);
                }
            }
        }

        if (*paginas_asignadas >= paginas_necesarias) {

            return;
        }
    }



}
