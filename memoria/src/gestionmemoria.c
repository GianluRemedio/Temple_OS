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
t_proceso_memoria* buscar_proceso_por_pid(int pid){
    bool buscar_proceso(void* ptr) {
        t_proceso_memoria* proceso = (t_proceso_memoria*) ptr;
        return proceso->pid == pid;
    }

    t_proceso_memoria* proceso = list_find(lista_procesos_memoria, buscar_proceso);
    if (proceso != NULL) {
        return proceso;
    } else {
        log_error(memoria_logger, "No se encontró CPU para PID %d", pid);
    }
    return NULL;
}

bool hay_espacio_suficiente(int tamanio) {
    int paginas_necesarias = tamanio / TAM_PAGINA + (tamanio % TAM_PAGINA != 0 ? 1 : 0);
    int paginas_libres = 0;

    for (int i = 0; i < TAM_MEMORIA / TAM_PAGINA; i++) {
        if (tabla_paginas[i].libre) {
            paginas_libres++;
        }
        if (paginas_libres >= paginas_necesarias) {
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

    return (float) paginas_ocupadas / total_paginas * 100;  //  Calcula el porcentaje
}

int calcular_paginas_necesarias(int tamanio_proceso) {
    return (tamanio_proceso + TAM_PAGINA - 1) / TAM_PAGINA;  //  Redondea hacia arriba
}
void liberar_proceso_memoria(t_proceso_memoria* proceso, int cod_op) {
    for (int i = 0; i < list_size(proceso->tabla_paginas); i++) {
        t_pagina* pagina = list_get(proceso->tabla_paginas, i);
        pagina->libre = true;  // Marcar la página como disponible
    }
    if(cod_op == FINALIZAR_PROCESO){
        list_destroy(proceso->tabla_paginas);
        log_info(memoria_logger, "Proceso %d eliminado y memoria liberada.", proceso->pid);
        free(proceso);
        return;
    }
    else {log_info(memoria_logger, "Proceso %d swapeado y memoria liberada.", proceso->pid);
    }
}

int obtener_tamanio_proceso(t_proceso_memoria* proceso) {
    return proceso->paginas * TAM_PAGINA;  //  Multiplica el número de páginas por el tamaño de cada página
}

void mostrar_barra_memoria() {
    int total_barras = 20;  // Número de bloques en la barra
    float porcentaje = porcentaje_memoria_ocupada();
    int barras_ocupadas = (porcentaje / 100.0) * total_barras;

    printf("Memoria: [");
    for (int i = 0; i < total_barras; i++) {
        if (i < barras_ocupadas) {
            printf("█");  // Parte ocupada
        } else {
            printf("-");  // Parte libre
        }
    }
    printf("] %.2f%%\n", porcentaje);
}

void recibir_finalizacion_proceso(int socket_kernel) {

    t_buffer* buffer = recibir_buffer(socket_kernel);
    if (buffer == NULL) {
        log_error(memoria_logger, "Error al recibir buffer de finalización de proceso.");
        return;
    }

    int pid = extraer_int(buffer);  //  Obtener el PID del proceso a eliminar
    liberar_buffer(buffer);

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) {
        log_warning(memoria_logger, "El proceso %d no existe en Memoria.", pid);
        int respuesta = 0;
        enviarRespuestaFinalizacionProceso(respuesta, socket_kernel);
        return;
    }

    liberar_proceso_memoria(proceso, FINALIZAR_PROCESO);

    //  Confirmar al Kernel que el proceso fue eliminado correctamente
    int respuesta = 1;
    enviarRespuestaFinalizacionProceso(respuesta, socket_kernel);
    mostrar_barra_memoria();
}

void asignar_pagina_a_tabla(t_proceso_memoria* proceso, int pagina_fisica, int indice_pagina) {
    int nivel_actual = 0;
    t_tabla_paginas* tabla = list_get(proceso->niveles_tablas, nivel_actual);

    while (nivel_actual < CANTIDAD_NIVELES - 1) {
        int indice_tabla = indice_pagina % ENTRADAS_POR_TABLA;
        if (!tabla->entradas[indice_tabla].presente) {
            tabla->entradas[indice_tabla].referencia = nivel_actual + 1;
            tabla->entradas[indice_tabla].presente = true;
        }
        tabla = list_get(proceso->niveles_tablas, nivel_actual + 1);
        nivel_actual++;
    }

    int indice_final = indice_pagina % ENTRADAS_POR_TABLA;
    tabla->entradas[indice_final].referencia = pagina_fisica;
    tabla->entradas[indice_final].presente = true;
}

void sumar_acceso_tablas(t_proceso_memoria* proceso) {
    proceso->accesos_tablas++;
    usleep(RETARDO_MEMORIA * 1000);
}
int swap_out(int pid) {
    log_info(memoria_logger, "PID: %d - Iniciando Swap OUT", pid);
    log_info(memoria_logger, "EL PATH ES %s ", PATH_SWAPFILE);
    FILE* swapfile = fopen(PATH_SWAPFILE, "ab"); 
    if (!swapfile) {
        log_error(memoria_logger, "Error al abrir swapfile.bin");
        return 0;
    }

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error(memoria_logger, "Proceso %d no encontrado", pid);
        fclose(swapfile);
        return 0;
    }

    for (int i = 0; i < list_size(proceso->tabla_paginas); i++) {
        t_entrada_tabla * pagina = list_get(proceso->tabla_paginas, i);
        
        fwrite(pagina, sizeof(t_pagina), 1, swapfile);
        pagina->presente = false; // Marcamos la página como ausente en Memoria
    }

    liberar_proceso_memoria(proceso, SUSPENDER_PROCESO); // Elimina el proceso de memoria activa
    fclose(swapfile);
    log_info(memoria_logger, "PID: %d - Swap OUT exitoso", pid);
    return 1;
}
int swap_in(int pid) {
    log_info(memoria_logger, "PID: %d - Iniciando Swap IN", pid);

    FILE* swapfile = fopen(PATH_SWAPFILE, "ab"); 
    if (!swapfile) {
        log_error(memoria_logger, "Error al abrir swapfile.bin");
        return 0;
    }

    // Recuperamos el proceso desde la lista de suspendidos
    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error(memoria_logger, "Proceso %d no está en Swap.", pid);
        fclose(swapfile);
        return 0;
    }

    // Restauramos las páginas desde SWAP
    for (int i = 0; i < list_size(proceso->tabla_paginas); i++) {
        t_entrada_tabla* entrada = list_get(proceso->tabla_paginas, i);
        fread(entrada, sizeof(t_entrada_tabla), 1, swapfile);
        entrada->presente = true; // Marcamos la página como activa en memoria
    }
    fclose(swapfile);

    list_add(lista_procesos_memoria, proceso);

    log_info(memoria_logger, "PID: %d - Swap IN exitoso, proceso restaurado.", pid);
    return 1;
}
void liberar_recursos(){
    list_destroy_and_destroy_elements(lista_procesos_memoria, free);
    list_destroy_and_destroy_elements(lista_cpus, free);
    list_destroy(lista_tablas_paginas);
    config_destroy(memoria_config);
    log_destroy(memoria_logger);
    log_destroy(memoria_log_debug);
    free(tabla_paginas);
}
