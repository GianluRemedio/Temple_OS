#include "../includes/memoria.h"

int main(int argc, char* argv[]) {
    //INICIAR MEMORIA
    iniciar_memoria();
    //INICIAR SERVIDOR KERNEL
    puerto_escucha_kernel_fd = iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
    //INICIAR SERVIDOR CPU
    puerto_escucha_cpu_fd= iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
     
     pthread_t hilo_kernel, hilo_cpu;
     pthread_create(&hilo_kernel, NULL,gestionar_conexiones, NULL);
     pthread_create(&hilo_cpu, NULL,gestionar_conexiones, NULL);
     pthread_detach(hilo_kernel);
     pthread_join(hilo_cpu, NULL);
}

void* gestionar_conexiones(void* _) {
    while (1) {
        int nuevo_cliente_fd = esperar_cliente(puerto_escucha_cpu_fd, memoria_logger);
        if (nuevo_cliente_fd < 0) {
            log_error(memoria_logger, "Error al aceptar cliente.");
            continue;
        }

        log_info(memoria_logger, "Nuevo cliente conectado - FD: %d", nuevo_cliente_fd);

        //  Esperar el primer mensaje del cliente
        int cod_op = recibir_operacion(nuevo_cliente_fd);

        if (cod_op == ENVIAR_NOMBRE_A_MEMORIA) { //  CPU
            log_info(memoria_logger, "Identificado como CPU - FD: %d", nuevo_cliente_fd);

            t_cpu_conectada* nueva_cpu = malloc(sizeof(t_cpu_conectada));
            if (nueva_cpu == NULL) {
                log_error(memoria_logger, "Error al asignar memoria para nueva CPU.");
                close(nuevo_cliente_fd);
                exit(EXIT_FAILURE);
            }
            
            nueva_cpu->fd_cpu = nuevo_cliente_fd;
            nueva_cpu->cod_op_inicial= cod_op;
            list_add(lista_cpus, nueva_cpu);
            int* fd_cpu = malloc(sizeof(int));
            *fd_cpu = nuevo_cliente_fd;
            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_memoria_cpu, nueva_cpu);
            pthread_detach(hilo_cpu);
        } 
        else { //  Kernel
            log_info(memoria_logger, "Identificado como Kernel - FD: %d", nuevo_cliente_fd);

            int* fd_kernel = malloc(sizeof(int));
            *fd_kernel = nuevo_cliente_fd;

            pthread_t hilo_kernel;
            pthread_create(&hilo_kernel, NULL, (void*)atender_memoria_kernel, NULL);
            pthread_detach(hilo_kernel);
        } 
    }
}