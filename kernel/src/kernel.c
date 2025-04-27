#include "../includes/kernel.h"

t_list* lista_io = NULL;

t_io* crear_io(int socket) {
    t_io* io = malloc(sizeof(t_io));
    io->socket = socket;
    return io;
}

void anadir_io(t_io* io) {
    list_add(lista_io, io);
}

void liberar_io(t_io* io) {
    free(io->nombre_io);
    free(io);
}

int main(int argc, char* argv[]) {
    //INICIAR KERNEL
    iniciar_kernel();
    //Iniciar servidor de IO

    escucha_io_fd = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger);


    //Iniciar servidor de CPU
    escucha_dispatch_fd = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    escucha_interrupt_fd = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger);
    //Iniciar como cliente de memoria
    memoria_fd = crear_conexion_cliente(IP_MEMORIA,PUERTO_MEMORIA );

    //esperar que se conecte io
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

        t_io* nuevo_io = crear_io(*fd_conexion_io); // Crear una sola vez
        if (list_add(lista_io, nuevo_io) == -1) {
            log_error(kernel_logger, "Error al agregar el IO a la lista");
            free(nuevo_io);  // Liberar memoria si falla
            free(fd_conexion_io); // También liberar fd
            continue;
        }
    }

    //esperar que se conecte cpu
    log_info(kernel_log_debug,"Kernel: Esperando conexion de CPU dispatch");
    cl_dispatch_fd = esperar_cliente(escucha_dispatch_fd, kernel_logger);
    log_info(kernel_log_debug,"Kernel: Esperando conexion de CPU interrupt");
    cl_interrupt_fd = esperar_cliente(escucha_interrupt_fd, kernel_logger);

    //Atender los mensajes de cpu - DISPATCH
    pthread_t hilo_cpu_dispatch;
    pthread_create(&hilo_cpu_dispatch, NULL, (void*)atender_kernel_cpu_dispatch, NULL);
    pthread_detach(hilo_cpu_dispatch);
    //Atender los mensajes de cpu- INTERRUPT
    pthread_t hilo_cpu_interrupt;
    pthread_create(&hilo_cpu_interrupt,NULL,(void*)atender_kernel_cpu_interrupt,NULL);
    pthread_detach(hilo_cpu_interrupt);
    //Atender los mensajes de io
    pthread_t hilo_io;
    pthread_create(&hilo_io,NULL,(void*)atender_kernel_io,NULL);
    pthread_detach(hilo_io);
    log_info(kernel_log_debug,"Kernel: Esperando mensajes de  IO");
    //Atender los mensajes de memoria
    pthread_t hilo_memoria;
    pthread_create(&hilo_memoria,NULL,(void*)atender_kernel_memoria,NULL);
    pthread_join(hilo_memoria,NULL);


return EXIT_SUCCESS;
}
