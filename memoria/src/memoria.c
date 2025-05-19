#include "../includes/memoria.h"

int main(int argc, char* argv[]) {
    //INICIAR MEMORIA
    iniciar_memoria();

    //-- CPU
     puerto_escucha_cpu_fd= iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
     log_info(memoria_log_debug, "Se inicio el server para CPU!");

     cl_cpu_fd=esperar_cliente(puerto_escucha_cpu_fd, memoria_logger);
     log_info(memoria_log_debug, "Se conecto CPU!");

    pthread_t hilo_cpu;
    pthread_create(&hilo_cpu,NULL,(void*)atender_memoria_cpu,NULL);
    pthread_detach(hilo_cpu);

    //-- KERNEL

    puerto_escucha_kernel_fd = iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
    log_info(memoria_logger, "Servidor listo para Kernel!");

    while (1) {
        cl_kernel_fd = esperar_cliente(puerto_escucha_kernel_fd, memoria_logger);
        if (cl_kernel_fd == -1) {
            log_error(memoria_logger, "Error al conectar con Kernel, reintentando...");
            continue;
        }
        log_info(memoria_logger, "Se conectó Kernel!");

        // Crear un hilo nuevo para cada conexión de Kernel
        pthread_t hilo_kernel;
        pthread_create(&hilo_kernel, NULL, (void*)atender_memoria_kernel, NULL);
        pthread_detach(hilo_kernel);
    }

    return EXIT_SUCCESS;
}
