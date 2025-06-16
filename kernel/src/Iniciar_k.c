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

    //iniciar semaforos
    sem_init(&sem_procesos_en_ready, 0, 0);
    sem_init(&sem_procesos_en_new_o_suspended, 0, 0);
    sem_init(&sem_desalojo_completado, 0, 0);
}

void iniciar_config(){
    kernel_config = config_create("../kernel.config");
    if(kernel_config == NULL){
        kernel_config = config_create("./kernel.config");
        if(kernel_config == NULL){
            perror("No se pudo cargar el archivo de configuracion");
            exit(EXIT_FAILURE);
        }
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
    kernel_logger = log_create("cliente.log", "CL_LOG", 1, log_level_from_string(LOG_LEVEL));
if(kernel_logger == NULL){
    perror("Log nulo, no se pudo crear o encontrar el archivo.");
    exit(EXIT_FAILURE);
}
kernel_log_debug = log_create("cliente.log", "CL,LOG", 1, LOG_LEVEL_TRACE);
if(kernel_log_debug == NULL){
    perror("Log Nulo. No se pudo crear o encontrar el archivo");
    exit (EXIT_FAILURE);
}
}
void imprimir_configs(){
log_info(kernel_logger, "KERNEL ALGORITMO PLANIFICACION: %s", ALGORITMO_INGRESO_A_READY);
}
