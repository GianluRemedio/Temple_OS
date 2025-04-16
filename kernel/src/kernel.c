#include "kernel.h"
int main(int argc, char* argv[]) {
    //INICIAR KERNEL
    iniciar_kernel();
    //Iniciar servidor de IO
    escucha_io_fd = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger);
    //Iniciar servidor de CPU
    escucha_dispatch_fd = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    escucha_interrupt_fd = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger);
    //Iniciar como cliente de memoria
    //memoria_fd = crear_conexion_cliente(PUERTO_MEMORIA, IP_MEMORIA);

    //esperar que se conecte io
    cl_io_fd = esperar_cliente(escucha_io_fd, kernel_logger);
    //esperar que se conecte cpu
    cl_dispatch_fd = esperar_cliente(escucha_dispatch_fd, kernel_logger);
    cl_interrupt_fd = esperar_cliente(escucha_interrupt_fd, kernel_logger);
return EXIT_SUCCESS;
}
