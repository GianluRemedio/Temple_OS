#include "../includes/iniciar_m.h"

void iniciar_memoria() {
    lista_procesos_memoria = list_create();
    lista_cpus = list_create();
    lista_tablas_paginas=list_create();
    lista_indices_swap = list_create();

    iniciar_config();
    iniciar_loggers();
    iniciar_paginas();
}



void iniciar_config() {
    memoria_config = config_create("../memoria.config");
    if(memoria_config == NULL){
        memoria_config = config_create("./memoria.config");
        if(memoria_config == NULL){
            perror("No se pudo cargar el archivo de configuracion");
            exit(EXIT_FAILURE);
        }
}

PUERTO_ESCUCHA = config_get_string_value(memoria_config, "PUERTO_ESCUCHA");
TAM_MEMORIA = config_get_int_value(memoria_config, "TAM_MEMORIA");
TAM_PAGINA = config_get_int_value(memoria_config, "TAM_PAGINA");
ENTRADAS_POR_TABLA = config_get_int_value(memoria_config, "ENTRADAS_POR_TABLA");
CANTIDAD_NIVELES = config_get_int_value(memoria_config, "CANTIDAD_NIVELES");
RETARDO_MEMORIA = config_get_int_value(memoria_config, "RETARDO_MEMORIA");
PATH_SWAPFILE = config_get_string_value(memoria_config, "PATH_SWAPFILE");
RETARDO_SWAP = config_get_int_value(memoria_config, "RETARDO_SWAP");
LOG_LEVEL = config_get_string_value(memoria_config, "LOG_LEVEL");
DUMP_PATH = config_get_string_value(memoria_config, "DUMP_PATH");
PATH_INSTRUCCIONES = config_get_string_value(memoria_config, "PATH_INSTRUCCIONES");
}
void iniciar_loggers() {
    memoria_logger = log_create("memoria.log", "MEMORIA", 1, log_level_from_string(LOG_LEVEL));
    if (memoria_logger == NULL) {
        perror("No se pudo crear o encontrar el archivo");
        exit(EXIT_FAILURE);
    }

    memoria_log_debug = log_create("memoria.log", "MEMORIA", 1, LOG_LEVEL_TRACE);
    if (memoria_log_debug == NULL) {
        perror("No se pudo crear o encontrar el archivo");
        exit(EXIT_FAILURE);
    }
}

void iniciar_paginas() {
    int total_paginas = TAM_MEMORIA / TAM_PAGINA;
    tabla_paginas = malloc(total_paginas * sizeof(t_pagina));

    if (tabla_paginas == NULL) {
        log_error(memoria_logger, "Error al asignar memoria para la tabla de páginas.");
        exit(EXIT_FAILURE);
    }

    paginas_libres = total_paginas;  //  Inicializar el contador

    for (int i = 0; i < total_paginas; i++) {
        tabla_paginas[i].numero_pagina = i;
        tabla_paginas[i].libre = true;
    }
    memoria_usuario = malloc(TAM_MEMORIA);
    if (memoria_usuario == NULL) {
        log_error(memoria_logger, "No se pudo reservar memoria de usuario.");
        exit(EXIT_FAILURE);
    }
    memset(memoria_usuario, 0, TAM_MEMORIA); // inicializa en cero
    
    log_info(memoria_logger, "Memoria inicializada con %d páginas. Libres: %d", total_paginas, paginas_libres);
    log_info(memoria_logger, "Memoria inicializada con %d páginas. Libres: %d", total_paginas, paginas_libres);
}
void inicializar_tablas_paginacion(t_proceso_memoria* proceso) {
    proceso->niveles_tablas = list_create();  //  Asegurar que la lista de tablas existe

    for (int i = 0; i < CANTIDAD_NIVELES; i++) {
        t_tabla_paginas* nueva_tabla = malloc(sizeof(t_tabla_paginas));
        nueva_tabla->entradas = malloc(sizeof(t_entrada_tabla) * ENTRADAS_POR_TABLA);  //  Asignamos memoria dinámica

        for (int j = 0; j < ENTRADAS_POR_TABLA; j++) {
            nueva_tabla->entradas[j].numero_entrada = j;
            nueva_tabla->entradas[j].presente = false;  //  Inicialmente, las entradas no están cargadas
            nueva_tabla->entradas[j].referencia = -1;   //  Sin referencia asignada
        }

        list_add(proceso->niveles_tablas, nueva_tabla);
    }

    log_info(memoria_logger, "Tablas de paginación inicializadas con %d niveles.", CANTIDAD_NIVELES);
}