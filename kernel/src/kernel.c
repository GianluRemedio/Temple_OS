#include "../includes/kernel.h"

t_list* lista_io = NULL;

t_io* crear_io(int socket) {
    t_io* io = malloc(sizeof(t_io));
    io->socket = socket;
    io->nombre_io = NULL; // Asegurarnos de que nombre_io esté inicializado a NULL
    return io;
}

void anadir_io(t_io* io) {
    list_add(lista_io, io);
}

void liberar_io(t_io* io) {
    if (io != NULL) {
        free(io->nombre_io);  // Liberar el nombre_io si fue asignado dinámicamente
        free(io);  // Liberar la estructura t_io
    }
}

void liberar_lista_io() {
    for (int i = 0; i < list_size(lista_io); i++) {
        t_io* io = list_get(lista_io, i);
        liberar_io(io);
    }
    list_destroy(lista_io);  // Liberar la lista después de liberar todos los elementos
}

int main(int argc, char* argv[]) {
    // INICIAR KERNEL
    iniciar_kernel();

    // Iniciar servidor de IO
    escucha_io_fd = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger);

    // Iniciar servidor de CPU
    escucha_dispatch_fd = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    escucha_interrupt_fd = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger);
<<<<<<< HEAD
    //Iniciar como cliente de memoria
    memoria_fd = crear_conexion_cliente(IP_MEMORIA,PUERTO_MEMORIA);

    //esperar que se conecte io
    cl_io_fd = esperar_cliente(escucha_io_fd, kernel_logger);
    log_info(kernel_log_debug, "Se conecto CPU!");
    //esperar que se conecte cpu
=======

    // Iniciar como cliente de memoria
    memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);

    // Esperar que se conecte IO
    log_info(kernel_log_debug,"Kernel: Esperando conexion de IO");

    while (1) {
        pthread_t thread;
        int *fd_conexion_io = malloc(sizeof(int));
        if (*fd_conexion_io == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No hay conexiones pendientes todavía → no logueo como error
                free(fd_conexion_io);
                continue;
            }
            log_error(kernel_logger, "Fallo grave en accept(): %s", strerror(errno));
            free(fd_conexion_io);
            continue;
        }

        pthread_create(&thread, NULL, (void*) atender_kernel_io, fd_conexion_io);
        pthread_detach(thread);

        t_io* nuevo_io = crear_io(*fd_conexion_io);  // Crear una sola vez
        if (list_add(lista_io, nuevo_io) == -1) {
            log_error(kernel_logger, "Error al agregar el IO a la lista");
            liberar_io(nuevo_io);  // Liberar memoria si falla al agregar a la lista
            free(fd_conexion_io);  // También liberar fd
            continue;
        }
    }

    // Esperar que se conecte CPU
    log_info(kernel_log_debug,"Kernel: Esperando conexion de CPU dispatch");
>>>>>>> ce4d5f03787a7a2e94df2028e18ff8735e3eff41
    cl_dispatch_fd = esperar_cliente(escucha_dispatch_fd, kernel_logger);
    log_info(kernel_log_debug, "Se conecto CPU - DISPATCH!");
    cl_interrupt_fd = esperar_cliente(escucha_interrupt_fd, kernel_logger);
    log_info(kernel_log_debug, "Se conecto CPU - INTERRUPT!");

    // Atender los mensajes de CPU - DISPATCH
    pthread_t hilo_cpu_dispatch;
    pthread_create(&hilo_cpu_dispatch, NULL, (void*)atender_kernel_cpu_dispatch, NULL);
    pthread_detach(hilo_cpu_dispatch);

    // Atender los mensajes de CPU- INTERRUPT
    pthread_t hilo_cpu_interrupt;
    pthread_create(&hilo_cpu_interrupt,NULL,(void*)atender_kernel_cpu_interrupt,NULL);
    pthread_detach(hilo_cpu_interrupt);

    // Atender los mensajes de IO
    pthread_t hilo_io;
    pthread_create(&hilo_io,NULL,(void*)atender_kernel_io,NULL);
    pthread_detach(hilo_io);
    log_info(kernel_log_debug,"Kernel: Esperando mensajes de IO");

    // Atender los mensajes de memoria
    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria,NULL,(void*)atender_kernel_memoria,NULL);
    pthread_join(hilo_memoria,NULL);

    // Liberar recursos al finalizar
    liberar_lista_io();  // Liberar toda la lista de IOs al finalizar
    return EXIT_SUCCESS;
}