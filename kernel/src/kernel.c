#include "../includes/kernel.h"

t_io* crear_io(int socket) {
    t_io* io = malloc(sizeof(t_io));
    io->socket = socket;
    io->nombre_io = NULL;
    io->bloqueado = false;
    io->lista_procesos_esperando_io = list_create();
    return io;
}

void anadir_io(t_io* io) {
    list_add(lista_io, io);
}

void liberar_io(t_io* io) {
    if (io != NULL) {
        free(io->nombre_io);
        close(io->socket);
        list_destroy(io->lista_procesos_esperando_io);
        free(io);
    }
}

void liberar_lista_io() {
    for (int i = 0; i < list_size(lista_io); i++) {
        t_io* io = list_get(lista_io, i);
        liberar_io(io);
    }
    list_destroy(lista_io);
}

// Hilo para aceptar múltiples conexiones IO
void* escuchar_conexiones_io(void* _) {
    while (1) {
        int socket_io = esperar_cliente(escucha_io_fd, kernel_logger);
        if (socket_io != -1) {
            log_info(kernel_logger, "Se conectó un nuevo módulo IO");

            t_io* nuevo_io = crear_io(socket_io);
            anadir_io(nuevo_io);

            // Lanzar hilo para atender a este IO
            pthread_t hilo_io;
            int* fd_io = malloc(sizeof(int));
            *fd_io = socket_io;
            pthread_create(&hilo_io, NULL, atender_kernel_io, fd_io);
            pthread_detach(hilo_io);
        }
    }
    return NULL;
}


int main(int argc, char* argv[]) {
    iniciar_kernel();


    // Iniciar servidores
    escucha_io_fd = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger);
    escucha_dispatch_fd = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    escucha_interrupt_fd = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger);

    if (escucha_io_fd == -1 || escucha_dispatch_fd == -1 || escucha_interrupt_fd == -1) {
        log_error(kernel_logger, "Error al iniciar uno o más servidores");
        exit(EXIT_FAILURE);
    }

    // Conexión con Memoria
    memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    if (memoria_fd == -1) {
        log_error(kernel_logger, "No se pudo conectar a Memoria");
        exit(EXIT_FAILURE);
    }

    // Hilo para aceptar múltiples IO
    pthread_t hilo_escucha_io;
    pthread_create(&hilo_escucha_io, NULL, escuchar_conexiones_io, NULL);
    pthread_detach(hilo_escucha_io);

    // Conexión con CPU
    log_info(kernel_log_debug, "Esperando conexión de CPU dispatch");
    cl_dispatch_fd = esperar_cliente(escucha_dispatch_fd, kernel_logger);
    log_info(kernel_logger, "Se conectó CPU - DISPATCH");

    log_info(kernel_log_debug, "Esperando conexión de CPU interrupt");
    cl_interrupt_fd = esperar_cliente(escucha_interrupt_fd, kernel_logger);
    log_info(kernel_logger, "Se conectó CPU - INTERRUPT");

    // Hilos para atender CPU y Memoria
    pthread_t hilo_cpu_dispatch, hilo_cpu_interrupt, hilo_memoria;

    pthread_create(&hilo_cpu_dispatch, NULL, (void*)atender_kernel_cpu_dispatch, NULL);
    pthread_detach(hilo_cpu_dispatch);

    pthread_create(&hilo_cpu_interrupt, NULL, (void*)atender_kernel_cpu_interrupt, NULL);
    pthread_detach(hilo_cpu_interrupt);

    pthread_create(&hilo_memoria, NULL, (void*)atender_kernel_memoria, NULL);
    pthread_join(hilo_memoria, NULL);

    liberar_lista_io();
    return EXIT_SUCCESS;
}
