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
void iniciar_loggers(){
    cpu_logger = log_create(string_from_format("./%s.log", nombre_cpu), nombre_cpu, 1, log_level_from_string(LOG_LEVEL));
    if (cpu_logger == NULL){
        perror("No se pudo crear o encontrar el archivo. (log CPU)");
        exit(EXIT_FAILURE);
    }
     cpu_debug_logger = log_create(string_from_format("./%s.log", nombre_cpu), nombre_cpu, 1, LOG_LEVEL_INFO);
    if (cpu_debug_logger == NULL){
        perror("No se pudo crear o encontrar el archivo. (log debug CPU)");
        exit(EXIT_FAILURE);
    }
    }





/* int conectar_a_servidor(char* ip, int puerto, char* nombre) {
    struct sockaddr_in direccion;
    direccion.sin_family = AF_INET;
    direccion.sin_addr.s_addr = inet_addr(ip);
    direccion.sin_port = htons(puerto);

    int socket_cliente = socket(AF_INET, SOCK_STREAM, 0);
    if (connect(socket_cliente, (void*)&direccion, sizeof(direccion)) != 0) {
        log_error(logger, "No se pudo conectar con %s", nombre);
        return -1;
    }

    log_info(logger, "Conectado a %s (socket: %d)", nombre, socket_cliente);
    return socket_cliente;
}
int get_log_level_from_string(const char* level) {
    if (strcmp(level, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(level, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(level, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(level, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(level, "ERROR") == 0) return LOG_LEVEL_ERROR;
    return LOG_LEVEL_INFO;
}
 */

