#include "cpu.h"



int main(void) {

    iniciar_loggers();
    iniciar_config();
    log_info(cpu_logger, "CPU iniciada");

    socket_memoria = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    socket_dispatch = crear_conexion_cliente(IP_KERNEL, PUERTO_ESCUCHA_DISPATCH);
    socket_interrupt = crear_conexion_cliente(IP_KERNEL, PUERTO_ESCUCHA_INTERRUPT);

    // Esperar mensajes, por ahora no hace más que conectarse.
   /*  // Limpieza
    close(socket_memoria);
    close(socket_dispatch);
    close(socket_interrupt);
    config_destroy(config);
    log_destroy(logger); */

    return 0;
} 