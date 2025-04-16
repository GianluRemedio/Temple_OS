#include "cpu.h"



int main(int argc, char* argv[]) {
    cargar_config("cpu.config");

    logger = log_create("cpu.log", "CPU", true, get_log_level_from_string(LOG_LEVEL));
    log_info(logger, "CPU iniciada");

    socket_memoria = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    socket_dispatch = crear_conexion_cliente(IP_KERNEL, PUERTO_KERNEL_DISPATCH);
    socket_interrupt = crear_conexion_cliente(IP_KERNEL, PUERTO_KERNEL_INTERRUPT);

    // Esperar mensajes, por ahora no hace más que conectarse.
   /*  // Limpieza
    close(socket_memoria);
    close(socket_dispatch);
    close(socket_interrupt);
    config_destroy(config);
    log_destroy(logger); */

    return 0;
} 