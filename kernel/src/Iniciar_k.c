#include "../includes/iniciar_k.h"

void iniciar_kernel(){
    iniciar_config();
    iniciar_loggers();
    imprimir_configs();
    lista_io = list_create();
    lista_cpu = list_create();
    cola_new = list_create();
    cola_ready = list_create();
    cola_blocked = list_create();
    cola_exec = list_create();
    cola_suspended_ready = list_create();
    cola_suspended_blocked = list_create();
    cola_exit = list_create();
    lista_cpu_pendientes = list_create();

    //iniciar semaforos
    sem_init(&sem_procesos_en_ready, 0, 0);
    sem_init(&sem_procesos_en_new_o_suspended, 0, 0);
    sem_init(&sem_desalojo_completado, 0, 0);
}

void iniciar_config(){
    char exe_path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len == -1) {
        perror("No se pudo obtener la ruta del ejecutable");
        exit(EXIT_FAILURE);
    }
    exe_path[len] = '\0';

    // Obtener el directorio del ejecutable
    char* dir = dirname(exe_path);

    // Intentar con ./kernel.config
    char config_path[PATH_MAX];
    snprintf(config_path, sizeof(config_path), "%s/kernel.config", dir);
    kernel_config = config_create(config_path);

    // Si no está, intentar con ../kernel.config
    if (kernel_config == NULL) {
        snprintf(config_path, sizeof(config_path), "%s/../kernel.config", dir);
        kernel_config = config_create(config_path);
    }

    if (kernel_config == NULL) {
        perror("No se pudo cargar el archivo de configuración");
        exit(EXIT_FAILURE);
    }

    IP_MEMORIA = config_get_string_value(kernel_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(kernel_config, "PUERTO_MEMORIA");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_INTERRUPT");
    PUERTO_ESCUCHA_IO = config_get_string_value(kernel_config, "PUERTO_ESCUCHA_IO");
    ALGORITMO_INGRESO_A_READY= config_get_string_value(kernel_config, "ALGORITMO_INGRESO_A_READY");
    ALGORITMO_CORTO_PLAZO = config_get_string_value(kernel_config, "ALGORITMO_CORTO_PLAZO");
    ALFA = atof(config_get_string_value(kernel_config, "ALFA"));
    TIEMPO_SUSPENSION = config_get_int_value(kernel_config, "TIEMPO_SUSPENSION");
    LOG_LEVEL = config_get_string_value(kernel_config, "LOG_LEVEL");
    ESTIMACION_INICIAL=config_get_int_value(kernel_config, "ESTIMACION_INICIAL");
    if(IP_MEMORIA == NULL || PUERTO_MEMORIA == NULL || PUERTO_ESCUCHA_DISPATCH == NULL || PUERTO_ESCUCHA_INTERRUPT == NULL || PUERTO_ESCUCHA_IO == NULL || ALGORITMO_INGRESO_A_READY == NULL || ALGORITMO_CORTO_PLAZO == NULL || ALFA == 0 || TIEMPO_SUSPENSION == 0 || LOG_LEVEL == NULL || ESTIMACION_INICIAL==0){
        printf("Error al intentar cargar el config.");
        exit(EXIT_FAILURE);}

}
void iniciar_loggers(){
    kernel_logger = log_create("kernel.log", "K_LOG", 1, log_level_from_string(LOG_LEVEL));
if(kernel_logger == NULL){
    perror("Log nulo, no se pudo crear o encontrar el archivo.");
    exit(EXIT_FAILURE);
}
kernel_log_debug = log_create("kernel.log", "k,LOG", 1, LOG_LEVEL_TRACE);
if(kernel_log_debug == NULL){
    perror("Log Nulo. No se pudo crear o encontrar el archivo");
    exit (EXIT_FAILURE);
}
}
void imprimir_configs(){
log_info_seguro(kernel_logger, "KERNEL ALGORITMO PLANIFICACION: %s", ALGORITMO_INGRESO_A_READY);
}
