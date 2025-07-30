#include "../includes/mmu.h"


static int puntero_clock = 0;

int contador_accesos = 0;
pthread_mutex_t mutex_tlb = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cache = PTHREAD_MUTEX_INITIALIZER;


/* bool es_entrada_tlb_del_pid(void* elemento) {
    entrada_tlb* e = (entrada_tlb*) elemento;
    pthread_mutex_lock(&mutex_contexto_proceso);
    bool respuesta= e->pid == pid_ejecutando;
    pthread_mutex_unlock(&mutex_contexto_proceso);
    return respuesta;
}

bool es_entrada_cache_del_pid(void* elemento) {
    entrada_cache* e = (entrada_cache*) elemento;
    pthread_mutex_lock(&mutex_contexto_proceso);
    bool respuesta= e->pid == pid_ejecutando;
    pthread_mutex_unlock(&mutex_contexto_proceso);
    return respuesta;
} */
// -------------------- TLB --------------------



void limpiar_tlb() {
    list_destroy_and_destroy_elements(tlb, free);
    tlb = list_create();
}

int buscar_en_tlb(int pid, int pagina) {
    if (ENTRADAS_TLB == 0 || tlb == NULL) return -1;

    pthread_mutex_lock(&mutex_tlb);
    /*
    log_info_seguro(cpu_logger, "Contenido actual de la TLB:");
    for (int i = 0; i < list_size(tlb); i++) {
        entrada_tlb* e = list_get(tlb, i);
        log_info_seguro(cpu_logger, "TLB[%d] -> PID: %d, Pagina: %d, Marco: %d, Timestamp: %s", i, e->pid, e->pagina, e->marco, e->timestamp);
    }
    */

    for (int i = 0; i < list_size(tlb); i++) {
        entrada_tlb* entrada = list_get(tlb, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            if (string_equals_ignore_case(REEMPLAZO_TLB, "LRU")) {
                free(entrada->timestamp);
                entrada->timestamp = string_itoa(++contador_accesos);
            }
            pthread_mutex_unlock(&mutex_tlb);
            return entrada->marco;
        }
    }
    pthread_mutex_unlock(&mutex_tlb);
    return -1;
}

//TODO: CAMBIAR TIMESTAMP DE PROCESOS PARA LA TLB PARA QUE SEA UN ENTERO Y NO UN STRING


void agregar_a_tlb(int pid, int pagina, int marco) {
    if (ENTRADAS_TLB == 0 || tlb == NULL) return;

    pthread_mutex_lock(&mutex_tlb);

    entrada_tlb* nueva = malloc(sizeof(entrada_tlb));
    nueva->pid = pid;
    nueva->pagina = pagina;
    nueva->marco = marco;
    nueva->timestamp = string_itoa(++contador_accesos);

    if (list_size(tlb) < ENTRADAS_TLB) {
        list_add(tlb, nueva);
        log_info_seguro(cpu_logger, "TLB - Agregada entrada: PID=%d, Pagina=%d, Marco=%d", pid, pagina, marco);
    } else {
        int index_victima = 0;
        if (string_equals_ignore_case(REEMPLAZO_TLB, "LRU")) {
            int min_time = atoi(((entrada_tlb*)list_get(tlb, 0))->timestamp);
            for (int i = 1; i < list_size(tlb); i++) {
                entrada_tlb* e = list_get(tlb, i);
                int time = atoi(e->timestamp);
                if (time < min_time) {
                    min_time = time;
                    index_victima = i;
                }
            }
        } else if (string_equals_ignore_case(REEMPLAZO_TLB, "FIFO")) {
            index_victima = 0;
        }

        entrada_tlb* victima = list_remove(tlb, index_victima);
        log_info_seguro(cpu_logger, "TLB - Reemplazo: PID=%d, Pagina=%d, Marco=%d", victima->pid, victima->pagina, victima->marco);
        free(victima->timestamp);
        free(victima);
        list_add(tlb, nueva);
        log_info_seguro(cpu_logger, "TLB - Agregada entrada: PID=%d, Pagina=%d, Marco=%d", pid, pagina, marco);
    }

    pthread_mutex_unlock(&mutex_tlb);
}




// -------------------- Caché --------------------


char* buscar_en_cache(int pid, int pagina) {
    if (ENTRADAS_CACHE == 0 || cache == NULL) {
        log_error_seguro(cpu_logger,"no existe cache");
        return NULL;}

    pthread_mutex_lock(&mutex_cache);

    log_info_seguro(cpu_logger, "Contenido actual de la Cache:");
    for (int i = 0; i < list_size(cache); i++) {
        entrada_cache* e = list_get(cache, i);
        log_info_seguro(cpu_logger, "Cache[%d] -> PID: %d, Pagina: %d, Uso: %d, Modificado: %d", i, e->pid, e->pagina, e->bit_uso, e->bit_modificado);
    }

    for (int i = 0; i < list_size(cache); i++) {
        entrada_cache* entrada = list_get(cache, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            entrada->bit_uso = true;
            pthread_mutex_unlock(&mutex_cache);
            return entrada->contenido;
        }
    }

    pthread_mutex_unlock(&mutex_cache);
    return NULL;
}


void agregar_a_cache(int pid, int pagina, char* nuevo_contenido, int offset, int longitud, bool modificado) {
    if (ENTRADAS_CACHE == 0 || cache == NULL) {
        log_debug_seguro(cpu_logger, "no hay para agregar a la cache");
        return;
    }

    pthread_mutex_lock(&mutex_cache);

    // Buscar si ya existe la entrada
    for (int i = 0; i < list_size(cache); i++) {
        entrada_cache* entrada = list_get(cache, i);
        if (entrada->pid == pid && entrada->pagina == pagina) {
            log_info_seguro(cpu_logger, "Cache - Página ya presente, actualizando contenido en offset %d", offset);
            memcpy(entrada->contenido + offset, nuevo_contenido, longitud);
            entrada->bit_uso = true;
            entrada->bit_modificado = modificado || entrada->bit_modificado;
            pthread_mutex_unlock(&mutex_cache);
            return;
        }
    }

    // Crear nueva entrada
    entrada_cache* nueva = malloc(sizeof(entrada_cache));
    nueva->pid = pid;
    nueva->pagina = pagina;
    nueva->contenido = calloc(1, TAM_PAGINA);
    memcpy(nueva->contenido + offset, nuevo_contenido, longitud);
    nueva->bit_uso = true;
    nueva->bit_modificado = modificado;

    if (list_size(cache) < ENTRADAS_CACHE) {
        list_add(cache, nueva);
        log_info_seguro(cpu_logger, "Cache - Agregada nueva entrada: PID=%d, Pagina=%d", pid, pagina);
    } else {
        int reemplazo = -1;
        int size = list_size(cache);

        if (string_equals_ignore_case(REEMPLAZO_CACHE, "CLOCK")) {
            // CLOCK simple
            for (int i = 0; i < size * 2; i++) {
                entrada_cache* actual = list_get(cache, puntero_clock);
                if (!actual->bit_uso) {
                    reemplazo = puntero_clock;
                    break;
                } else {
                    actual->bit_uso = false;
                }
                puntero_clock = (puntero_clock + 1) % size;
            }
        } else if (string_equals_ignore_case(REEMPLAZO_CACHE, "CLOCK-M")) {
            // CLOCK Mejorado con repeticiones hasta encontrar víctima
            while (reemplazo == -1) {
                // Primera pasada: buscar U=0 y M=0
                for (int i = 0; i < size; i++) {
                    entrada_cache* actual = list_get(cache, puntero_clock);
                    if (!actual->bit_uso && !actual->bit_modificado) {
                        reemplazo = puntero_clock;
                        break;
                    }
                    puntero_clock = (puntero_clock + 1) % size;
                }

                // Segunda pasada: buscar U=0 y M=1, limpiando U=1
                if (reemplazo == -1) {
                    for (int i = 0; i < size; i++) {
                        entrada_cache* actual = list_get(cache, puntero_clock);
                        if (!actual->bit_uso && actual->bit_modificado) {
                            reemplazo = puntero_clock;
                            break;
                        }
                        if (actual->bit_uso)
                            actual->bit_uso = false;

                        puntero_clock = (puntero_clock + 1) % size;
                    }
                }
            }
        }

        entrada_cache* victima = list_get(cache, reemplazo);
        if (victima->bit_modificado) {
            actualizar_memoria_con_pagina_modificada(victima->pid, victima->pagina, victima->contenido);
        }

        free(victima->contenido);
        free(victima);
        list_replace(cache, reemplazo, nueva);
        log_info_seguro(cpu_logger, "Cache - Reemplazada entrada en posición %d con PID=%d, Pagina=%d", reemplazo, pid, pagina);
        puntero_clock = (reemplazo + 1) % size;
    }

    pthread_mutex_unlock(&mutex_cache);
}


void actualizar_cache_si_modificada(int pid) {
    for (int i = 0; i < list_size(cache); i++) {
        entrada_cache* entrada = list_get(cache, i);
        if (entrada->pid == pid && entrada->bit_modificado) {
            actualizar_memoria_con_pagina_modificada(entrada->pid, entrada->pagina, entrada->contenido);
            entrada->bit_modificado = false;
        }
    }
}

void destruir_entrada_tlb(void* e) {
    entrada_tlb* entrada = (entrada_tlb*) e;
    free(entrada->timestamp);
    free(entrada);
}
void destruir_entrada_cache(void* e) {
    entrada_cache* entrada = (entrada_cache*) e;
    log_debug_seguro(cpu_logger, "Liberando entrada de cache: PID=%d, Pagina=%d", entrada->pid, entrada->pagina);
    free(entrada->contenido);
    free(entrada);
}

void limpiar_tlb_de_pid(int pid) {
    if (tlb == NULL) return;
    pthread_mutex_lock(&mutex_tlb);

    for (int i = 0; i < list_size(tlb); ) {
        entrada_tlb* entrada = list_get(tlb, i);
        if (entrada->pid == pid) {
            free(entrada->timestamp);
            free(entrada);
            list_remove(tlb, i);
        }
        else{
            i++;
        }
    }
    log_info_seguro(cpu_logger, "PID: %d - TLB limpiada", pid);
    pthread_mutex_unlock(&mutex_tlb);
}
// void limpiar_cache_de_pid(int pid) {
//     if (cache == NULL) return;
//     pthread_mutex_lock(&mutex_cache);
//     for (int i = 0; i < list_size(cache); i++) {
//         entrada_cache* entrada = list_get(cache, i);
//         if (entrada->pid == pid && entrada->bit_modificado) {
//             actualizar_memoria_con_pagina_modificada(entrada->pid, entrada->pagina, entrada->contenido);
//         }
//     }
//     list_remove_and_destroy_by_condition(cache, es_entrada_cache_del_pid, destruir_entrada_cache);
//     pthread_mutex_unlock(&mutex_cache);
//     log_info(cpu_logger, "PID: %d - Caché limpiada", pid);
// }

void limpiar_cache_de_pid(int pid) {
    if (cache == NULL) return;
    pthread_mutex_lock(&mutex_cache);

    for (int i = 0; i < list_size(cache); ) {
        entrada_cache* entrada = list_get(cache, i);
        if (entrada->pid == pid) {
            if (entrada->bit_modificado) {
                actualizar_memoria_con_pagina_modificada(entrada->pid, entrada->pagina, entrada->contenido);
            }
            log_debug_seguro(cpu_logger, "Liberando entrada de cache: PID=%d, Pagina=%d", entrada->pid, entrada->pagina);
            free(entrada->contenido);
            free(entrada);
            list_remove(cache, i); // no incrementás i
        } else {
            i++; // solo si no eliminaste
        }
    }

    pthread_mutex_unlock(&mutex_cache);
    log_info_seguro(cpu_logger, "PID: %d - Caché limpiada", pid);
}


// Función auxiliar para calcular potencias enteras
int potencia_entera(int base, int exponente) {
    int resultado = 1;
    for (int i = 0; i < exponente; ++i) {
        resultado *= base;
    }
    return resultado;
}

int* obtener_entradas_niveles(int direccion_logica, int cantidad_niveles, int entradas_por_tabla, int* desplazamiento_out) {
    int nro_pagina = direccion_logica / TAM_PAGINA;
    *desplazamiento_out = direccion_logica % TAM_PAGINA;

    int* entradas = malloc(sizeof(int) * cantidad_niveles);
    if (entradas == NULL) {
        return NULL; // Manejo de error por falta de memoria
    }

    for (int nivel = 0; nivel < cantidad_niveles; nivel++) {
        int exponente = cantidad_niveles - 1 - nivel;
        int potencia = potencia_entera(entradas_por_tabla, exponente);
        entradas[nivel] = (nro_pagina / potencia) % entradas_por_tabla;
    }

    return entradas;
}

int solicitar_marco_a_memoria(int pid, int* entradas, int niveles) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, niveles);
    for (int i = 0; i < niveles; i++) {
        //log_info_seguro(cpu_logger, "Entrada: %d", entradas[i]);

        agregar_int_a_buffer(buffer, entradas[i]);
    }

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SOLICITAR_MARCO, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(socket_memoria_fd);
    if (cod_op != RESPUESTA_MARCO) return -1;

    t_buffer* respuesta = recibir_buffer(socket_memoria_fd);
    if (!respuesta) {
        log_error_seguro(cpu_logger, "Error: buffer nulo al recibir marco de memoria");
        return -1;
    }
    int marco = extraer_int(respuesta);

    liberar_buffer(respuesta);
    log_debug_seguro(cpu_logger, "numero de marco = %d", marco);
    return marco;
}

int traducir_direccion_logica(int direccion_logica, int pid) {
    int desplazamiento;
    int* entradas = obtener_entradas_niveles(direccion_logica, CANTIDAD_NIVELES, ENTRADAS_POR_TABLA, &desplazamiento);
    if (!entradas) {
        log_error_seguro(cpu_logger, "Error al calcular entradas de niveles para PID %d", pid);
        return -1;
    }

    int nro_pagina = direccion_logica / TAM_PAGINA;

    // 1. Buscar en TLB
    int marco = buscar_en_tlb(pid, nro_pagina);
    if (marco != -1) {
        log_info_seguro(cpu_logger, "PID: %d - TLB HIT - Pagina: %d", pid, nro_pagina);
    } else {
        log_info_seguro(cpu_logger, "PID: %d - TLB MISS - Pagina: %d", pid, nro_pagina);
        marco = solicitar_marco_a_memoria(pid, entradas, CANTIDAD_NIVELES);
        if (marco == -1) {
            log_error_seguro(cpu_logger, "Error al obtener marco para PID %d", pid);
            free(entradas);
            return -1;
        }
        agregar_a_tlb(pid, nro_pagina, marco);
        log_info_seguro(cpu_logger, "PID: %d - OBTENER MARCO - Página: %d - Marco: %d", pid, nro_pagina, marco);
    }

    free(entradas);

    int direccion_fisica = marco * TAM_PAGINA + desplazamiento;
   // log_info_seguro(cpu_logger, "PID: %d - Dirección lógica %d traducida a física %d", pid, direccion_logica, direccion_fisica);
    return direccion_fisica;
}

// -------------------- Actualización de memoria --------------------

void actualizar_memoria_con_pagina_modificada(int pid, int pagina, char* contenido) {
    int direccion_logica = pagina * TAM_PAGINA;
    int direccion_fisica = traducir_direccion_logica(direccion_logica, pid);
    if (direccion_fisica != -1) {
        t_buffer* buffer = crear_buffer();
        agregar_int_a_buffer(buffer, pid);
        agregar_int_a_buffer(buffer, direccion_fisica);
        agregar_string_a_buffer(buffer, contenido);
        t_paquete* paquete = crear_paquete_con_codigo_de_operacion(ESCRIBIR_MEMORIA, buffer);
        enviar_paquete(paquete, socket_memoria_fd);
        liberar_paquete(paquete);

      log_info_seguro(cpu_logger, "PID: %d - Memory Update - Página: %d - Frame: %d",
               pid, pagina, direccion_fisica / TAM_PAGINA);
    } else {
        log_error_seguro(cpu_logger, "No se pudo traducir dirección lógica para actualizar memoria (PID: %d, Página: %d)",
                  pid, pagina);
    }
    int cod_operacion = recibir_operacion(socket_memoria_fd);
    if (cod_operacion != RESPUESTA_ESCRITURA) {
        log_error_seguro(cpu_logger, "Error al confirmar escritura de página modificada (PID: %d, Página: %d)", pid, pagina);
    }
    t_buffer* buffer_respuesta_escritura_de_cache_memoria=recibir_buffer(socket_memoria_fd);
    int respuesta_escritura_cache_a_memoria = extraer_int(buffer_respuesta_escritura_de_cache_memoria);
    if(respuesta_escritura_cache_a_memoria!=1){
        log_info_seguro(cpu_logger,"No se pudo escribir el contenido de cache en memoria");
    }
    else{

    log_info_seguro(cpu_logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s",
    pid, direccion_fisica, contenido);

    }
    liberar_buffer(buffer_respuesta_escritura_de_cache_memoria);
}


void escribir_directamente_en_memoria(int pid, int direccion_logica, char* valor) {
    int direccion_fisica = traducir_direccion_logica(direccion_logica, pid);
    if (direccion_fisica == -1) {
        log_error_seguro(cpu_logger, "No se pudo traducir dirección lógica %d", direccion_logica);
        return;
    }
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, direccion_fisica);
    agregar_string_a_buffer(buffer, valor);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(ESCRIBIR_MEMORIA, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);

    int cod_operacion = recibir_operacion(socket_memoria_fd);
    if (cod_operacion != RESPUESTA_ESCRITURA) {
        log_error_seguro(cpu_logger, "Error al confirmar escritura directa (PID: %d)", pid);
        return;
    }

    t_buffer* buffer_respuesta = recibir_buffer(socket_memoria_fd);
    int resultado = extraer_int(buffer_respuesta);
    liberar_buffer(buffer_respuesta);
    if (resultado != 1) {
        log_info_seguro(cpu_logger, "No se pudo escribir directamente en memoria");
    } else {
        log_info_seguro(cpu_logger, "PID: %d - Acción: ESCRIBIR - Dirección Física: %d - Valor: %s",
                        pid, direccion_fisica, valor);
    }
}
