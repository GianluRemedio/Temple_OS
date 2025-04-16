#include "iniciar_cpu.h"

void cargar_config(char* path_config) {
    config = config_create(path_config);

    if (config == NULL) {
        printf("No se pudo leer el archivo de config\n");
        exit(EXIT_FAILURE);
    }

    IP_MEMORIA = config_get_string_value(config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_string_value(config, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH = config_get_string_value(config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT = config_get_string_value(config, "PUERTO_KERNEL_INTERRUPT");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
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
 */
int get_log_level_from_string(const char* level) {
    if (strcmp(level, "TRACE") == 0) return LOG_LEVEL_TRACE;
    if (strcmp(level, "DEBUG") == 0) return LOG_LEVEL_DEBUG;
    if (strcmp(level, "INFO") == 0) return LOG_LEVEL_INFO;
    if (strcmp(level, "WARNING") == 0) return LOG_LEVEL_WARNING;
    if (strcmp(level, "ERROR") == 0) return LOG_LEVEL_ERROR;
    return LOG_LEVEL_INFO; 
}
