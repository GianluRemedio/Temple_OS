#include "../includes/iniciar_cpu.h"
bool ejecutando_proceso;

void inicializar_cpu(){

    iniciar_config();
    iniciar_loggers();
    ejecutando_proceso = false;
    tlb=list_create();
    cache=list_create();
    pthread_mutex_init(&mutex_contexto_proceso, NULL);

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

    // Intentar con ./cpu.config
    char config_path[PATH_MAX];
    snprintf(config_path, sizeof(config_path), "%s/%s.config", dir, nombre_cpu);

    cpu_config = config_create(config_path);

    // Si no está, intentar con ../cpu.config
    if (cpu_config == NULL) {
        snprintf(config_path, sizeof(config_path), "%s/../%s.config", dir, nombre_cpu);

        cpu_config = config_create(config_path);
    }

    if (cpu_config == NULL) {
        perror("No se pudo cargar el archivo de configuración");
        exit(EXIT_FAILURE);
    }

    IP_MEMORIA = config_get_string_value(cpu_config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(cpu_config, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(cpu_config, "IP_KERNEL");
    PUERTO_ESCUCHA_DISPATCH = config_get_string_value(cpu_config, "PUERTO_ESCUCHA_DISPATCH");
    PUERTO_ESCUCHA_INTERRUPT = config_get_string_value(cpu_config, "PUERTO_ESCUCHA_INTERRUPT");
    LOG_LEVEL = config_get_string_value(cpu_config, "LOG_LEVEL");

    ENTRADAS_TLB = config_get_int_value(cpu_config, "ENTRADAS_TLB");
    ENTRADAS_CACHE = config_get_int_value(cpu_config, "ENTRADAS_CACHE");
    RETARDO_CACHE = config_get_int_value(cpu_config, "RETARDO_CACHE");
    REEMPLAZO_CACHE = config_get_string_value(cpu_config, "REEMPLAZO_CACHE");
    REEMPLAZO_TLB = config_get_string_value(cpu_config, "REEMPLAZO_TLB");

    if(IP_MEMORIA == NULL || PUERTO_MEMORIA == NULL || IP_KERNEL == NULL || PUERTO_ESCUCHA_DISPATCH == NULL || PUERTO_ESCUCHA_INTERRUPT == NULL  || LOG_LEVEL == NULL ||
       ENTRADAS_TLB < 0 || ENTRADAS_CACHE < 0 || RETARDO_CACHE < 0 || REEMPLAZO_CACHE == NULL || REEMPLAZO_TLB == NULL){
    printf("Error al intentar cargar el config.");
    exit(EXIT_FAILURE);}

}
void iniciar_loggers() {
    char* path_log = string_from_format("./%s.log", nombre_cpu);
    char* path_log_formateado = string_from_format(path_log, nombre_cpu);
    cpu_logger = log_create(path_log_formateado, nombre_cpu, 1, log_level_from_string(LOG_LEVEL));
    free(path_log);
    free(path_log_formateado); 

    if (cpu_logger == NULL) {
        perror("No se pudo crear o encontrar el archivo. (log CPU)");
        exit(EXIT_FAILURE);
    }

    char* path_debug_log = string_from_format("./%s_debug.log", nombre_cpu);
    char* path_debug_log_formateado = string_from_format(path_debug_log, nombre_cpu);
    cpu_debug_logger = log_create(path_debug_log_formateado, nombre_cpu, 1, LOG_LEVEL_INFO);
    free(path_debug_log);
    free(path_debug_log_formateado);  

    if (cpu_debug_logger == NULL) {
        perror("No se pudo crear o encontrar el archivo. (log debug CPU)");
        exit(EXIT_FAILURE);
    }
}





