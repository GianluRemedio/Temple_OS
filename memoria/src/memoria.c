#include "../includes/memoria.h"

void manejar_sigint(int sig) {
    log_debug_seguro(memoria_logger, "Terminando por Ctrl+C...");
    liberar_recursos();
    exit(0);
}

int main(int argc, char* argv[]) {
    //signal(SIGINT, manejar_sigint);
    iniciar_memoria();
    puerto_escucha_fd = iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
    pthread_t hilo;
    pthread_create(&hilo, NULL, gestionar_conexiones, NULL);
    pthread_join(hilo, NULL);
    liberar_recursos(); // por si termina naturalmente
}

void* gestionar_conexiones(void* _) {
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
    pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, NULL);

    pthread_cleanup_push((void (*)(void*))close, (void*)(intptr_t)puerto_escucha_fd); // cierra el socket si se cancela

    while (1) {
        int nuevo_cliente_fd = esperar_cliente(puerto_escucha_fd, memoria_logger);
        if (nuevo_cliente_fd < 0) {
            log_error_seguro(memoria_logger, "Error al aceptar cliente.");
            continue;
        }

        int cod_op = recibir_operacion(nuevo_cliente_fd);

        if (cod_op == HANDSHAKE_C_M) { // CPU
            t_cpu_conectada* nueva_cpu = malloc(sizeof(t_cpu_conectada));
            if (nueva_cpu == NULL) {
                log_error_seguro(memoria_logger, "Error al asignar memoria para nueva CPU.");
                close(nuevo_cliente_fd);
                pthread_exit(NULL);
            }

            nueva_cpu->fd_cpu = nuevo_cliente_fd;
            nueva_cpu->cod_op_inicial = cod_op;

            pthread_mutex_lock(&mutex_lista_cpus);
            list_add(lista_cpus, nueva_cpu);
            pthread_mutex_unlock(&mutex_lista_cpus);

            pthread_t hilo_cpu;
            pthread_create(&hilo_cpu, NULL, atender_memoria_cpu, nueva_cpu);

            pthread_t* hilo_guardado = malloc(sizeof(pthread_t));
            *hilo_guardado = hilo_cpu;
            pthread_mutex_lock(&mutex_lista_hilos);
            list_add(lista_hilos, hilo_guardado);
            pthread_mutex_unlock(&mutex_lista_hilos);

        } else { // Kernel
            t_kernel_args* args = malloc(sizeof(t_kernel_args));
            args->cod_op = cod_op;
            args->socket_kernel = nuevo_cliente_fd;

            log_info_seguro(memoria_logger, "## Kernel Conectado - FD del socket: %d", nuevo_cliente_fd);

            pthread_t hilo_kernel;
            pthread_create(&hilo_kernel, NULL, atender_memoria_kernel, args);

            pthread_t* hilo_guardado = malloc(sizeof(pthread_t));
            *hilo_guardado = hilo_kernel;
            pthread_mutex_lock(&mutex_lista_hilos);
            list_add(lista_hilos, hilo_guardado);
            pthread_mutex_unlock(&mutex_lista_hilos);
        }

        pthread_testcancel(); // punto seguro de cancelación
    }

    pthread_cleanup_pop(0); // no cerrar el socket si termina normalmente
    return NULL;
}

