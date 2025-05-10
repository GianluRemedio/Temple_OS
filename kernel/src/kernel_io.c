#include "../includes/kernel_io.h"
void* atender_kernel_io(void* arg) {
    int fd_io = *(int*)arg;
    free(arg);  // Liberar fd_io después de desreferenciarlo

    int salida = 1;
    while (salida) {
        int cod_op = recibir_operacion(fd_io);

        switch (cod_op) {
        case ENVIAR_NOMBRE_DE_IO_A_KERNEL:
            recibir_nombre_io(fd_io);
            break;
        case FINALIZAR_BLOQ_IO:
            fin_io(fd_io);
            break;
        case -1:
            log_error(kernel_logger, "IO desconectado.");
            salida = 0;
            break;
        default:
            log_warning(kernel_logger, "Operación desconocida recibida de IO.");
            break;
        }
    }

    return NULL;
}

void recibir_nombre_io(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con nombre de IO.");
        return;
    }

    char* nombre_io = extraer_string(buffer);
    log_info(kernel_log_debug, "El nombre del IO es: %s", nombre_io);
    if (nombre_io == NULL) {
        log_error(kernel_logger, "Nombre de IO inválido.");
        liberar_buffer(buffer);
        return;
    }

    // Buscar el IO correspondiente por socket
    bool fd_correspondiente(void* ptr) {
        t_io* io = (t_io*) ptr;
        return io->socket == socket;
    }

    t_io* io_encontrado = list_find(lista_io, fd_correspondiente);
    if (io_encontrado != NULL) {
        io_encontrado->nombre_io = strdup(nombre_io);
    }

    free(nombre_io);
    liberar_buffer(buffer);
    enviar_confirmacion_handshake(socket);
}

// Enviar un mensaje de bloqueo de kernel a IO
// Envia el PID y el tiempo de bloqueo al IO correspondiente

void enviar_bloqueo_io(int socket, int pid, int tiempo_bloqueo) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, tiempo_bloqueo);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(BLOQUEAR_DISPOSITIVO_IO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}

void fin_io(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir datos de bloqueo.");
        return;
    }
    int pid = extraer_int(buffer);
    //completar
}