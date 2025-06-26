#include "../includes/kernel.h"

int main(int argc, char* argv[]) {


if (argc != 3) {
    fprintf(stderr, "Uso: %s [tamanio] [nombre_archivo]\n", argv[0]);
    return 1;
        }

    int tamanio_proceso = atoi(argv[1]); // Convierte el primer argumento a entero
    char *nombre_archivo = argv[2]; // El segundo argumento es el nombre del archivo


    iniciar_kernel();

    //crear proceso inicial
    crear_pcb(tamanio_proceso, nombre_archivo);

    //*ATENCION crear procesos de prueba
    // crear_pcb(600, "srt_short");
    // crear_pcb(200, "proceso2");
    // crear_pcb(300, "proceso3");


    // Iniciar servidores
    escucha_io_fd = iniciar_servidor(PUERTO_ESCUCHA_IO, kernel_logger);
    escucha_dispatch_fd = iniciar_servidor(PUERTO_ESCUCHA_DISPATCH, kernel_logger);
    escucha_interrupt_fd = iniciar_servidor(PUERTO_ESCUCHA_INTERRUPT, kernel_logger);

        //?me hace dudar esto
    if (escucha_io_fd == -1 || escucha_dispatch_fd == -1 || escucha_interrupt_fd == -1) {
        log_error(kernel_logger, "Error al iniciar uno o más servidores");
        exit(EXIT_FAILURE);
    }



    // Hilo para aceptar múltiples IO
    pthread_t hilo_escucha_io;
    pthread_create(&hilo_escucha_io, NULL, escuchar_conexiones_io, NULL);
    pthread_detach(hilo_escucha_io);

    // Hilo para aceptar múltiples CPUs
    pthread_t hilo_escucha_dispatch, hilo_escucha_interrupt;
    pthread_create(&hilo_escucha_dispatch, NULL, escuchar_conexiones_dispatch, NULL);
    pthread_create(&hilo_escucha_interrupt, NULL, escuchar_conexiones_interrupt, NULL);
    pthread_detach(hilo_escucha_dispatch);
    pthread_detach(hilo_escucha_interrupt);

    // Esperar a que el usuario presione ENTER para iniciar la planificación
    pthread_t hilo_espera_enter;
    pthread_create(&hilo_espera_enter, NULL, (void*)esperar_enter_para_iniciar, NULL);
    pthread_detach(hilo_espera_enter);

    //hilo para los planificadores
    pthread_t hilo_planificador;
    pthread_create(&hilo_planificador, NULL, (void*)planificador_largo_plazo, NULL);
    pthread_detach(hilo_planificador);
    //hilo para el planificador de corto plazo
    pthread_t hilo_planificador_corto;
    pthread_create(&hilo_planificador_corto, NULL, (void*)planificador_corto_plazo, NULL);
    pthread_join(hilo_planificador_corto,NULL);


    liberar_lista_io();

    return EXIT_SUCCESS;
}

t_io* crear_io(int socket) {
    t_io* io = malloc(sizeof(t_io));
    io->socket = socket;
    io->nombre_io = NULL;
    io->bloqueado = false;
    io->lista_procesos_esperando_io = list_create();
    // Inicializar lista de procesos esperando IO
    if (io->lista_procesos_esperando_io == NULL) {
        log_error(kernel_logger, "Error al crear lista de procesos esperando IO");
        free(io);
        return NULL;
    }
    return io;
}

void anadir_io(t_io* io) {
    list_add(lista_io, io);
}



void liberar_lista_io() {
    for (int i = 0; i < list_size(lista_io); i++) {
        t_io* io = list_get(lista_io, i);
        liberar_io(io);
    }
    list_destroy(lista_io);
}
t_cpu* crear_cpu(int socket_dispatch, int socket_interrupt) {
    t_cpu* cpu = malloc(sizeof(t_cpu));
    cpu->socket_dispatch = socket_dispatch;
    cpu->socket_interrupt = socket_interrupt;
    cpu->nombre_cpu = NULL;
    cpu->pid_en_ejecucion = -1;
    cpu->ocupada = false;

    return cpu;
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
void* escuchar_conexiones_dispatch(void* _) {
    while (1) {
        int socket_dispatch = esperar_cliente(escucha_dispatch_fd, kernel_logger);
        if (socket_dispatch != -1) {
            log_info(kernel_logger, "Se conectó una nueva CPU - Dispatch");

                t_cpu* nueva_cpu = crear_cpu(socket_dispatch, -1);
                list_add(lista_cpu, nueva_cpu);

                // Lanzar hilo para atender Dispatch de esta CPU
                pthread_t hilo_dispatch;
                int* fd_dispatch = malloc(sizeof(int));
                *fd_dispatch = socket_dispatch;
                pthread_create(&hilo_dispatch, NULL, atender_kernel_cpu_dispatch, fd_dispatch);
                pthread_detach(hilo_dispatch);
            } else {
                log_error(kernel_logger, "Error al recibir el nombre de la CPU.");
                close(socket_dispatch);
            }

    }
    return NULL;
}

void* escuchar_conexiones_interrupt(void* _) {
    while (1) {
        int socket_interrupt = esperar_cliente(escucha_interrupt_fd, kernel_logger);
        if (socket_interrupt != -1) {
            log_info(kernel_logger, "Se conectó una nueva CPU - Interrupt");

            // Esperar hasta que la CPU esté registrada antes de asignar Interrupt
            t_cpu* cpu_encontrado = NULL;
            while (cpu_encontrado == NULL) {
                bool fd_correspondiente(void* ptr) {
                    t_cpu* cpu = (t_cpu*) ptr;
                    return cpu->socket_interrupt == -1;
                }

                cpu_encontrado = list_find(lista_cpu, fd_correspondiente);

                if (cpu_encontrado == NULL) {
                    log_warning(kernel_logger, "Esperando que CPU Dispatch se registre...");
                    usleep(50000);  // Esperar 50ms antes de reintentar
                }
            }

            // Asignar el socket de Interrupt
            cpu_encontrado->socket_interrupt = socket_interrupt;

            // Lanzar hilo para atender Interrupt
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

    while (estado_STOP) {
        printf("\rPresione ENTER para empezar el planificador de largo plazo... \n");
        fflush(stdout);

        // Esperar entrada con timeout usando select()
        fd_set set;
        struct timeval timeout;

        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);

        timeout.tv_sec = 7, // cada cuantos segundos reimprime
        timeout.tv_usec = 0;

        int rv = select(STDIN_FILENO + 1, &set, NULL, NULL, &timeout);

        if (rv == -1) {
            perror("select");
            break;
        } else if (rv == 0) {
            // Timeout: reimprimir mensaje
            continue;
        } else {
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                if (strcmp(buffer, "\n") == 0) {
                    estado_STOP = false;

                    break;
                } else {
                    printf("\nEntrada no válida. Presione solo ENTER para continuar.\n");
                }
            }
        }
    }

    return NULL;
}

void limpiar_rescursos(){
    config_destroy(kernel_config);
    log_destroy(kernel_logger);
    log_destroy(kernel_log_debug);
}