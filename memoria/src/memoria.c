#include "../includes/memoria.h"

int main(int argc, char* argv[]) {
    //INICIAR MEMORIA
    iniciar_memoria();
   /*  //INICIAR SERVIDOR KERNEL
    puerto_escucha_kernel_fd = iniciar_servidor(PUERTO_ESCUCHA, memoria_logger); */
    //INICIAR SERVIDOR CPU
    puerto_escucha_fd= iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);

    pthread_t hilo;
    // pthread_create(&hilo_kernel, NULL,gestionar_conexiones, NULL);
     pthread_create(&hilo, NULL,gestionar_conexiones, NULL);
    // pthread_detach(hilo_kernel);
     pthread_join(hilo, NULL);
    //Liberar recursos 
    liberar_recursos();
}

void* gestionar_conexiones(void* _) {
    while (1) {
        int nuevo_cliente_fd = esperar_cliente(puerto_escucha_fd, memoria_logger);
        if (nuevo_cliente_fd < 0) {
            log_error_seguro(memoria_logger, "Error al aceptar cliente.");
            continue;
        }

        log_info_seguro(memoria_logger, "Nuevo cliente conectado - FD: %d", nuevo_cliente_fd);

        // Esperar el primer mensaje del cliente
        int cod_op = recibir_operacion(nuevo_cliente_fd);

        if (cod_op == HANDSHAKE_C_M) { // CPU
            log_info_seguro(memoria_logger, "Identificado como CPU - FD: %d", nuevo_cliente_fd);

            t_cpu_conectada* nueva_cpu = malloc(sizeof(t_cpu_conectada));
            if (nueva_cpu == NULL) {
                log_error_seguro(memoria_logger, "Error al asignar memoria para nueva CPU.");
                close(nuevo_cliente_fd);
                exit(EXIT_FAILURE);
            }

            nueva_cpu->fd_cpu = nuevo_cliente_fd;
            nueva_cpu->cod_op_inicial = cod_op;

            pthread_mutex_lock(&mutex_lista_cpus);
            list_add(lista_cpus, nueva_cpu);
            pthread_mutex_unlock(&mutex_lista_cpus);

            int* fd_cpu = malloc(sizeof(int));
            *fd_cpu = nuevo_cliente_fd;

            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_memoria_cpu, nueva_cpu);
            pthread_detach(hilo_cpu);
        } else { // Kernel
            t_kernel_args* args = malloc(sizeof(t_kernel_args));
            args->cod_op = cod_op;
            args->socket_kernel = nuevo_cliente_fd;

            log_info_seguro(memoria_logger, "## Kernel Conectado - FD del socket: %d", nuevo_cliente_fd);

            pthread_t hilo_kernel;
            pthread_create(&hilo_kernel, NULL, (void*)atender_memoria_kernel, (void*)args);
            pthread_detach(hilo_kernel);
        }
    }
}
