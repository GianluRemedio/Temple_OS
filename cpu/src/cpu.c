#include "cpu.h"

int main(int argc, char* argv[]) {

    saludar("cpu");
    
    return 0;
    
}
/* char* IP_MEMORIA;
int PUERTO_MEMORIA;
char* IP_KERNEL;
int PUERTO_KERNEL_DISPATCH;
int PUERTO_KERNEL_INTERRUPT;
char* LOG_LEVEL;

t_log* logger;
t_config* config;

int socket_memoria;
int socket_dispatch;
int socket_interrupt;

void cargar_config(char* path_config) {
    config = config_create(path_config);

    if (config == NULL) {
        printf("No se pudo leer el archivo de config\n");
        exit(EXIT_FAILURE);
    }

    IP_MEMORIA = config_get_string_value(config, "IP_MEMORIA");
    PUERTO_MEMORIA = config_get_int_value(config, "PUERTO_MEMORIA");
    IP_KERNEL = config_get_string_value(config, "IP_KERNEL");
    PUERTO_KERNEL_DISPATCH = config_get_int_value(config, "PUERTO_KERNEL_DISPATCH");
    PUERTO_KERNEL_INTERRUPT = config_get_int_value(config, "PUERTO_KERNEL_INTERRUPT");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
}

int conectar_a_servidor(char* ip, int puerto, char* nombre) {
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

int main(int argc, char* argv[]) {
    cargar_config("cpu.config");

    logger = log_create("cpu.log", "CPU", true, LOG_LEVEL_FROM_STRING(LOG_LEVEL));
    log_info(logger, "CPU iniciada");

    socket_memoria = conectar_a_servidor(IP_MEMORIA, PUERTO_MEMORIA, "Memoria");
    socket_dispatch = conectar_a_servidor(IP_KERNEL, PUERTO_KERNEL_DISPATCH, "Kernel Dispatch");
    socket_interrupt = conectar_a_servidor(IP_KERNEL, PUERTO_KERNEL_INTERRUPT, "Kernel Interrupt");

    // Esperar mensajes, por ahora no hace más que conectarse.

    // Limpieza
    close(socket_memoria);
    close(socket_dispatch);
    close(socket_interrupt);
    config_destroy(config);
    log_destroy(logger);

    return 0;
} */