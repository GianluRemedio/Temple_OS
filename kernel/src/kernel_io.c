#include "../includes/kernel_io.h"

void* atender_kernel_io(void* arg) {
    int fd_io = *(int*)arg;
    free(arg);  // Liberar fd_io después de desreferenciarlo, ya que fue asignado con malloc en main.
    bool salida = 1;
    while (salida) {
        int cod_op = recibir_operacion(fd_io);
        //todo: ver si hay que poner aca esta linea: *t_buffer buffer= recibir_buffer(socket); , ya que creo que todos los llamados lo utilizan
        switch (cod_op) {
        case ENVIAR_NOMBRE_DE_IO_A_KERNEL:
            recibir_nombre_io(fd_io);
            break;
        case -1:
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                log_error(kernel_logger, "DESCONEXION DE IO.");
                salida = 0;
                // No hay conexiones pendientes todavía → no logueo como error
                continue;
            }
            break;
        default:
            log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
            break;
        }
    }
}

void recibir_nombre_io(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer.");
        return;
    }

    char* nombre_io = extraer_string(buffer);
    log_info(kernel_log_debug, "El nombre del io es: %s", nombre_io);

    bool fd_correspondiente(void* ptr) {
        t_io* io = (t_io*) ptr;
        return io->socket == socket;
    }
    list_find(lista_io, fd_correspondiente);

    liberar_buffer(buffer);
}

void enviar_bloqueo_io(int socket, int pid, int tiempo_bloqueo) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, tiempo_bloqueo);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(BLOQUEAR_DISPOSITIVO_IO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}