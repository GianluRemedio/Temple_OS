#include "../includes/kernel.h"

void manejar_salida(int sig) {
    log_info_seguro(kernel_logger, "Finalizando Kernel por señal %d", sig);
    liberar_lista_io();
    limpiar_rescursos();
    exit(EXIT_SUCCESS);
}

int main(int argc, char* argv[]) {

    if (argc != 3) {
        fprintf(stderr, "Uso: %s [nombre_archivo] [tamanio]\n", argv[0]);
        return 1;
    }
    signal(SIGINT, manejar_salida);
    int tamanio_proceso = atoi(argv[2]); // Convierte el primer argumento a entero
    char *nombre_archivo = argv[1]; // El segundo argumento es el nombre del archivo


    iniciar_kernel();

    //crear proceso inicial
    crear_pcb(tamanio_proceso, nombre_archivo);



    // Iniciar servidores
    escucha_io_fd = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger);
    escucha_dispatch_fd = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    escucha_interrupt_fd = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger);

    if (escucha_io_fd == -1 || escucha_dispatch_fd == -1 || escucha_interrupt_fd == -1) {
        log_error_seguro(kernel_logger, "Error al iniciar uno o más servidores");
        exit(EXIT_FAILURE);
    }



    // Hilo para aceptar múltiples IO
    pthread_t hilo_escucha_io;
    pthread_create(&hilo_escucha_io, NULL, escuchar_conexiones_io, NULL);

    // Hilo para aceptar múltiples CPUs
    pthread_t hilo_escucha_dispatch, hilo_escucha_interrupt;

    pthread_create(&hilo_escucha_dispatch, NULL, escuchar_conexiones_dispatch, NULL);
    pthread_create(&hilo_escucha_interrupt, NULL, escuchar_conexiones_interrupt, NULL);

    // Esperar a que el usuario presione ENTER para iniciar la planificación
    pthread_t hilo_espera_enter;
    pthread_create(&hilo_espera_enter, NULL, (void*)esperar_enter_para_iniciar, NULL);

    //hilo para los planificadores
    pthread_t hilo_planificador;
    pthread_create(&hilo_planificador, NULL, (void*)planificador_largo_plazo, NULL);
    //hilo para el planificador de corto plazo
    pthread_t hilo_planificador_corto;
    pthread_create(&hilo_planificador_corto, NULL, (void*)planificador_corto_plazo, NULL);
    

    
    pthread_detach(hilo_escucha_io);
    pthread_detach(hilo_escucha_dispatch);
    pthread_detach(hilo_escucha_interrupt);
    pthread_join(hilo_espera_enter, NULL);
    pthread_join(hilo_planificador, NULL);
    pthread_join(hilo_planificador_corto, NULL);

    liberar_lista_io();
    limpiar_rescursos();
    return EXIT_SUCCESS;
}

// Hilo para aceptar múltiples conexiones IO
void* escuchar_conexiones_io(void* _) {
    while (1) {
        int socket_io = esperar_cliente(escucha_io_fd, kernel_logger);
        if (socket_io != -1) {

            pthread_t hilo_io;
            int* fd_io = malloc(sizeof(int));

            if (fd_io == NULL) {
                log_error_seguro(kernel_logger, "Fallo al reservar memoria para socket IO");
                close(socket_io);
                continue;
            }
            *fd_io = socket_io;

            if (pthread_create(&hilo_io, NULL, atender_kernel_io, fd_io) != 0) {
                log_error_seguro(kernel_logger, "Fallo al crear hilo para IO");
                free(fd_io);
                close(socket_io);
                continue;
            }
            pthread_detach(hilo_io);


        }
    }
    return NULL;
}
void* escuchar_conexiones_dispatch(void* _) {
    while (1) {
        int socket_dispatch = esperar_cliente(escucha_dispatch_fd, kernel_logger);
        if (socket_dispatch != -1) {

            pthread_t hilo_dispatch;
            int* fd_dispatch = malloc(sizeof(int));
            *fd_dispatch = socket_dispatch;
            pthread_create(&hilo_dispatch, NULL, atender_kernel_cpu_dispatch, fd_dispatch);
            pthread_detach(hilo_dispatch);
        } else {
            log_error_seguro(kernel_logger, "Error al recibir el nombre de la CPU.");
            close(socket_dispatch);
        }
    }
    return NULL;
}

void* escuchar_conexiones_interrupt(void* _) {
    while (1) {
        int socket_interrupt = esperar_cliente(escucha_interrupt_fd, kernel_logger);
        if (socket_interrupt != -1) {

            pthread_t hilo_interrupt;
            int* fd_interrupt = malloc(sizeof(int));
            *fd_interrupt = socket_interrupt;
            pthread_create(&hilo_interrupt, NULL, atender_kernel_cpu_interrupt, fd_interrupt);
            pthread_detach(hilo_interrupt);
        }
    }
    return NULL;
}



void* esperar_enter_para_iniciar(void* _) {
    char buffer[128];
    while (true) {
        pthread_mutex_lock(&mutex_estado_global);
        bool continuar = estado_STOP;
        pthread_mutex_unlock(&mutex_estado_global);

        if (!continuar) break;

        log_info_seguro(kernel_logger,"\rPresione ENTER para empezar el planificador de largo plazo...\n");
        fflush(stdout);

        fd_set set;
        struct timeval timeout;
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        timeout.tv_sec = 7;
        timeout.tv_usec = 0;

        int rv = select(STDIN_FILENO + 1, &set, NULL, NULL, &timeout);
        if (rv == -1) {
            log_error_seguro(kernel_logger,"select");
            break;
        } else if (rv == 0) {
            continue;
        } else {
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                if (strcmp(buffer, "\n") == 0) {
                    pthread_mutex_lock(&mutex_estado_global);
                    estado_STOP = false;
                    pthread_cond_signal(&cond_estado_cambiado);
                    pthread_mutex_unlock(&mutex_estado_global);
                    break;
                } else {
                    log_info_seguro(kernel_logger,"\nEntrada no válida. Presione solo ENTER para continuar.\n");
                }
            }
        }
    }
    return NULL;
}


void liberar_cpu(void* ptr) {
    t_cpu* cpu = (t_cpu*) ptr;
    if (cpu->logger_cpu) log_destroy(cpu->logger_cpu);
    if (cpu->nombre_cpu) free(cpu->nombre_cpu);
    free(cpu);
}

void liberar_cpu_pendiente(void* ptr) {
    t_cpu_pendiente* cpu = (t_cpu_pendiente*) ptr;
    if (cpu->nombre) free(cpu->nombre);
    free(cpu);
}


void limpiar_rescursos(){
    // Config y logs
    if (kernel_config) config_destroy(kernel_config);
    if (kernel_logger) log_destroy(kernel_logger);
    if (kernel_log_debug) log_destroy(kernel_log_debug);

    // CPUs
    if (lista_cpu) list_destroy_and_destroy_elements(lista_cpu, liberar_cpu);
    if (lista_cpu_pendientes) list_destroy_and_destroy_elements(lista_cpu_pendientes, liberar_cpu_pendiente);
    // Colas de procesos

    if (cola_exit) list_destroy(cola_exit);
    if (cola_ready) list_destroy(cola_ready);
    if (cola_blocked) list_destroy(cola_blocked);
    if (cola_new) list_destroy(cola_new);
    if (cola_exec) list_destroy(cola_exec);
    if (cola_suspended_ready) list_destroy(cola_suspended_ready);
    if (cola_suspended_blocked) list_destroy(cola_suspended_blocked);

    
    if (lista_io) liberar_lista_io(); 



}


