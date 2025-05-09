#include "../includes/io.h"

char* nombre;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <nombre_io>\n", argv[0]);
        return EXIT_FAILURE;
    }

    nombre = argv[1];

    iniciar_io();

    cl_io_fd = crear_conexion_cliente(IP_KERNEL, PUERTO_KERNEL);
    if (cl_io_fd == -1) {
        log_error(io_logger, "No se pudo conectar al Kernel.");
        return EXIT_FAILURE;
    }

    enviar_nombre_a_kernel();

    pthread_t hilo_kernel;
    pthread_create(&hilo_kernel, NULL, atender_io_kernel, NULL);
    pthread_join(hilo_kernel, NULL);

    return EXIT_SUCCESS;
}



