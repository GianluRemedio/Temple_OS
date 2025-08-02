#include "../includes/iniciar_m.h"

void iniciar_memoria() {
    lista_procesos_memoria = list_create();
    lista_cpus = list_create();
    lista_hilos=list_create();
    //lista_indices_swap = list_create();
    pthread_mutex_init(&mutex_tabla_paginas, NULL);
    pthread_mutex_init(&mutex_memoria_usuario, NULL);
    pthread_mutex_init(&mutex_lista_procesos, NULL);
    pthread_mutex_init(&mutex_lista_indices_swap, NULL);
    pthread_mutex_init(&mutex_swap_offset, NULL);
    pthread_mutex_init(&mutex_swapfile, NULL);
    pthread_mutex_init(&mutex_lista_cpus, NULL);
    pthread_mutex_init(&mutex_lista_hilos, NULL);
    iniciar_config();
    iniciar_loggers();
    iniciar_paginas();
    FILE* swapfile = fopen(PATH_SWAPFILE, "wb");
    if (swapfile) {
        fclose(swapfile);
        //log_info_seguro(memoria_logger, "Archivo swapfile.bin reiniciado correctamente.");
    } else {
        log_error_seguro(memoria_logger, "No se pudo reiniciar swapfile.bin.");
    }
}



void iniciar_config() {
    char exe_path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len == -1) {
        perror("No se pudo obtener la ruta del ejecutable");
        exit(EXIT_FAILURE);
    }
    exe_path[len] = '\0';

    // Obtener el directorio del ejecutable
    char* dir = dirname(exe_path);

    // Intentar con ./memoria.config
    char config_path[PATH_MAX];
    snprintf(config_path, sizeof(config_path), "%s/memoria.config", dir);
    memoria_config = config_create(config_path);

    // Si no está, intentar con ../memoria.config
    if (memoria_config == NULL) {
        snprintf(config_path, sizeof(config_path), "%s/../memoria.config", dir);
        memoria_config = config_create(config_path);
    }

    if (memoria_config == NULL) {
        perror("No se pudo cargar el archivo de configuración");
        exit(EXIT_FAILURE);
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
        log_error_seguro(memoria_logger, "Error al asignar memoria para la tabla de páginas.");
        exit(EXIT_FAILURE);
    }

    paginas_libres = total_paginas;  //  Inicializar el contador

    for (int i = 0; i < total_paginas; i++) {
        tabla_paginas[i].numero_pagina = i;
        tabla_paginas[i].libre = true;
    }
    memoria_usuario = malloc(TAM_MEMORIA);
    if (memoria_usuario == NULL) {
        log_error_seguro(memoria_logger, "No se pudo reservar memoria de usuario.");
        exit(EXIT_FAILURE);
    }
    memset(memoria_usuario, 0, TAM_MEMORIA); // inicializa en cero

    //log_info_seguro(memoria_logger, "Memoria inicializada con %d páginas. Libres: %d", total_paginas, paginas_libres);
}

void inicializar_tablas_paginacion_con_sub_tabla(t_proceso_memoria* proceso) {
    t_tabla_paginas* tabla_raiz = malloc(sizeof(t_tabla_paginas));
    if (tabla_raiz == NULL) {
        log_error_seguro(memoria_logger, "No se pudo crear tabla raíz");
        exit(EXIT_FAILURE);
    }

    tabla_raiz->entradas = list_create();
    proceso->tabla_raiz = tabla_raiz;

    log_info_seguro(memoria_logger, "Inicializando tablas multinivel para PID %d", proceso->pid);

    for (int i = 0; i < ENTRADAS_POR_TABLA; i++) {
        t_entrada_tabla* entrada = malloc(sizeof(t_entrada_tabla));
        if (entrada == NULL) {
            log_error_seguro(memoria_logger, "No se pudo crear entrada para PID %d", proceso->pid);
            exit(EXIT_FAILURE);
        }

        entrada->numero_entrada = i;
        entrada->presente = false;

        list_add(tabla_raiz->entradas, entrada);

        if (CANTIDAD_NIVELES == 1) {
            entrada->es_ultimo_nivel = true;
            entrada->referencia.marco = -1;
        } else {
            crear_subtabla(entrada, 1);
        }
    }

    log_info_seguro(memoria_logger, "Tablas de paginación inicializadas con %d niveles.", CANTIDAD_NIVELES);
}

void crear_subtabla(t_entrada_tabla* entrada, int nivel_actual) {
    if (CANTIDAD_NIVELES < 1) {
        log_error_seguro(memoria_logger, "CANTIDAD_NIVELES debe ser al menos 1. Valor actual: %d", CANTIDAD_NIVELES);
        exit(EXIT_FAILURE);
    }

    if (nivel_actual >= CANTIDAD_NIVELES) {
        log_error_seguro(memoria_logger, "Nivel actual %d excede la cantidad de niveles %d", nivel_actual, CANTIDAD_NIVELES);
        exit(EXIT_FAILURE);
    }

    bool es_ultimo = (nivel_actual == CANTIDAD_NIVELES - 1);

    if (es_ultimo) {
        entrada->es_ultimo_nivel = true;
        entrada->referencia.marco = -1;
        entrada->presente = false;
        return;
    }

    t_tabla_paginas* subtabla = malloc(sizeof(t_tabla_paginas));
    if (!subtabla) {
        log_error_seguro(memoria_logger, "No se pudo crear subtabla en nivel %d", nivel_actual);
        exit(EXIT_FAILURE);
    }

    subtabla->entradas = list_create();
    if (!subtabla->entradas) {
        log_error_seguro(memoria_logger, "No se pudo crear lista de entradas en subtabla nivel %d", nivel_actual);
        free(subtabla);
        exit(EXIT_FAILURE);
    }

    entrada->referencia.siguiente_tabla = subtabla;
    entrada->presente = true;
    entrada->es_ultimo_nivel = false;

    log_debug(memoria_logger, "Subtabla creada en nivel %d para entrada %d", nivel_actual, entrada->numero_entrada);

    for (int i = 0; i < ENTRADAS_POR_TABLA; i++) {
        t_entrada_tabla* subentrada = malloc(sizeof(t_entrada_tabla));
        if (!subentrada) {
            log_error_seguro(memoria_logger, "No se pudo crear subentrada en nivel %d", nivel_actual + 1);
            exit(EXIT_FAILURE);
        }

        subentrada->numero_entrada = i;
        subentrada->presente = false;

        list_add(subtabla->entradas, subentrada);

        crear_subtabla(subentrada, nivel_actual + 1);
    }
}

void crear_ruta_para_pagina(t_tabla_paginas* tabla_raiz, int nro_pagina) {
    t_tabla_paginas* actual = tabla_raiz;

    for (int nivel = 0; nivel < CANTIDAD_NIVELES; nivel++) {
        int idx = (nro_pagina / (int)pow(ENTRADAS_POR_TABLA, CANTIDAD_NIVELES - nivel - 1)) % ENTRADAS_POR_TABLA;

        while (list_size(actual->entradas) <= idx) {
            t_entrada_tabla* vacia = malloc(sizeof(t_entrada_tabla));
            vacia->numero_entrada = list_size(actual->entradas);
            vacia->presente = false;
            vacia->es_ultimo_nivel = false;
            vacia->referencia.siguiente_tabla = NULL;
            list_add(actual->entradas, vacia);
        }

        t_entrada_tabla* entrada = list_get(actual->entradas, idx);

        if (nivel == CANTIDAD_NIVELES - 1) {
            entrada->es_ultimo_nivel = true;
            entrada->referencia.marco = -1;
            entrada->presente = false;
        } else {
            if (!entrada->presente || !entrada->referencia.siguiente_tabla) {
                t_tabla_paginas* nueva = malloc(sizeof(t_tabla_paginas));
                nueva->entradas = list_create();
                entrada->referencia.siguiente_tabla = nueva;
                entrada->presente = true;
                entrada->es_ultimo_nivel = false;
                log_debug(memoria_logger, "Subtabla creada en nivel %d para entrada %d", nivel + 1, idx);
            }
            actual = entrada->referencia.siguiente_tabla;
        }
    }
}

void inicializar_tablas_paginacion(t_proceso_memoria* proceso) {
    t_tabla_paginas* tabla_raiz = malloc(sizeof(t_tabla_paginas));
    if (!tabla_raiz) {
        log_error_seguro(memoria_logger, "No se pudo crear tabla raíz");
        exit(EXIT_FAILURE);
    }

    tabla_raiz->entradas = list_create();
    proceso->tabla_raiz = tabla_raiz;

    log_info_seguro(memoria_logger, "Inicializando tablas multinivel para PID %d", proceso->pid);

    int paginas_necesarias = proceso->tamanio / TAM_PAGINA;
    if (proceso->tamanio % TAM_PAGINA != 0) paginas_necesarias++;

    for (int i = 0; i < paginas_necesarias; i++) {
        crear_ruta_para_pagina(tabla_raiz, i);
    }

    log_info_seguro(memoria_logger, "Tablas de paginación inicializadas con %d niveles.", CANTIDAD_NIVELES);
}
