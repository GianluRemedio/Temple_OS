#include "../includes/kernel.h"
//SOLO PARA PRUEBA
void prueba_syscall_io_multiple() {
    char* nombre_io = "IMPRESORA";
    int tiempo_bloqueo = 3000;

    // Crear primer PCB
    t_pcb* pcb1 = crear_pcb(64);

    manejar_syscall_io(pcb1, nombre_io, tiempo_bloqueo);

    // Crear segundo PCB
    t_pcb* pcb2 = crear_pcb(64);

    manejar_syscall_io(pcb2, nombre_io, tiempo_bloqueo);

    // Crear tercer PCB
    t_pcb* pcb3 = crear_pcb(64);

    manejar_syscall_io(pcb3, nombre_io, tiempo_bloqueo);

    // Verificar estados
    log_info(kernel_logger, "PCB1 estado: %d (esperado: BLOCKED)", pcb1->estado_actual);
    log_info(kernel_logger, "PCB2 estado: %d (esperado: BLOCKED)", pcb2->estado_actual);
    log_info(kernel_logger, "PCB3 estado: %d (esperado: BLOCKED)", pcb3->estado_actual);

    // Verificar que solo uno esté siendo atendido y los otros en la lista de espera
    t_io* io = buscar_io_por_nombre(nombre_io);
    if (io != NULL) {
        log_info(kernel_logger, "IO %s está %s", nombre_io, io->bloqueado ? "ocupado" : "libre");
        log_info(kernel_logger, "Cantidad de procesos esperando en IO %s: %d", nombre_io, list_size(io->lista_procesos_esperando_io));
    } else {
        log_error(kernel_logger, "No se encontró el IO %s", nombre_io);
    }
}
//fim SECCION PARA PRUEBAS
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

int main(int argc, char* argv[]) {
    iniciar_kernel();

    lista_io = list_create();
    lista_cpu = list_create();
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

    // Hilo para aceptar múltiples CPUs
    pthread_t hilo_escucha_dispatch, hilo_escucha_interrupt;
    pthread_create(&hilo_escucha_dispatch, NULL, escuchar_conexiones_dispatch, NULL);
    pthread_create(&hilo_escucha_interrupt, NULL, escuchar_conexiones_interrupt, NULL);
    pthread_detach(hilo_escucha_dispatch);
    pthread_detach(hilo_escucha_interrupt);



 // Hilos para  Memoria
    pthread_t  hilo_memoria;

    pthread_create(&hilo_memoria, NULL, (void*)atender_kernel_memoria, NULL);
    pthread_join(hilo_memoria, NULL);

    liberar_lista_io();

    return EXIT_SUCCESS;
}
