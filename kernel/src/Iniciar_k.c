#include "../includes/iniciar_k.h"

void iniciar_kernel() {
    iniciar_config();
    iniciar_loggers();
    imprimir_configs();

    lista_io = list_create();
}

void iniciar_loggers() {
    t_log_level nivel_log = log_level_from_string(LOG_LEVEL);

    kernel_logger = log_create("kernel.log", "KERNEL", true, nivel_log);
    if (kernel_logger == NULL) {
        perror("Error al crear el logger principal.");
        exit(EXIT_FAILURE);
    }

    kernel_log_debug = log_create("kernel_debug.log", "KERNEL_DEBUG", true, LOG_LEVEL_TRACE);
    if (kernel_log_debug == NULL) {
        perror("Error al crear el logger de debug.");
        exit(EXIT_FAILURE);
    }
}

void iniciar_config() {
    kernel_config = config_create("../kernel.config");
    if (kernel_config == NULL) {
        kernel_config = config_create("./kernel.config");
        if (kernel_config == NULL) {
            perror("No se pudo cargar el archivo de configuración.");
            exit(EXIT_FAILURE);
        }
    }

    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(kernel_config, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_IO");
    ALGORITMO_PLANIFICACION = config_get_string_value(kernel_config, "ALGORITMO_CORTO_PLAZO");
    ALGORITMO_COLA_NEW = config_get_string_value(kernel_config, "ALGORITMO_INGRESO_A_READY");
    ALFA = config_get_string_value(kernel_config, "ALFA");
    ESTIMACION_INICIAL = config_get_string_value(kernel_config, "ESTIMACION_INICIAL");
    TIEMPO_SUSPENSION = config_get_string_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");

    if (!IP_MEMORIA || !PUERTO_MEMORIA || !PUERTO_ESCUCHA_DISPATCH || !PUERTO_ESCUCHA_INTERRUPT ||
        !PUERTO_ESCUCHA_IO || !ALGORITMO_PLANIFICACION || !ALGORITMO_COLA_NEW || !ALFA ||
        !ESTIMACION_INICIAL || !TIEMPO_SUSPENSION || !LOG_LEVEL) {
        fprintf(stderr, "Error: faltan campos obligatorios en el archivo de configuración.\n");
        exit(EXIT_FAILURE);
    }
}

void imprimir_configs() {
    log_info(kernel_logger, "ALGORITMO CORTO PLAZO: %s", ALGORITMO_PLANIFICACION);
    log_info(kernel_logger, "ALGORITMO INGRESO A READY: %s", ALGORITMO_COLA_NEW);
    log_info(kernel_logger, "IP MEMORIA: %s", IP_MEMORIA);
    log_info(kernel_logger, "PUERTO MEMORIA: %s", PUERTO_MEMORIA);
    log_info(kernel_logger, "PUERTO DISPATCH: %s", PUERTO_ESCUCHA_DISPATCH);
    log_info(kernel_logger, "PUERTO INTERRUPT: %s", PUERTO_ESCUCHA_INTERRUPT);
    log_info(kernel_logger, "PUERTO IO: %s", PUERTO_ESCUCHA_IO);
    log_info(kernel_logger, "ALFA: %s", ALFA);
    log_info(kernel_logger, "ESTIMACION INICIAL: %s", ESTIMACION_INICIAL);
    log_info(kernel_logger, "TIEMPO SUSPENSION: %s", TIEMPO_SUSPENSION);
    log_info(kernel_logger, "LOG LEVEL: %s", LOG_LEVEL);
}