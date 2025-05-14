#include "../includes/kernel_io.h"

void liberar_io(t_io* io) {
    if (io != NULL) {
        free(io->nombre_io);
        free(io);
    }
}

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
        case FIN_IO:
            recibir_fin_io(fd_io);
            break;
        case -1:
            log_error(kernel_logger, "IO desconectado.");
            // Liberar el IO de la lista
            // Buscar el IO correspondiente por socket


            // y eliminarlo de la lista
            list_remove_element(lista_io, buscar_io_por_socket(fd_io));
            liberar_io(buscar_io_por_socket(fd_io));
            salida = 0;
            break;
        default:
            log_warning(kernel_logger, "Operación desconocida recibida. %d", cod_op);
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

    //OJO:SOLO ES PARA PRUEBAS
    printf("Iniciando prueba de syscall IO... cod op:%d \n",FIN_IO);
    // Simular syscall IO
    prueba_syscall_io_multiple();
    //FIN DE SECCION PARA PRUEBAS
}

void recibir_fin_io(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer de fin de IO.");
        return;
    }

    int pid = extraer_int(buffer);
    log_info(kernel_logger, "## (%d) finalizó IO y pasa a READY", pid);

    enviar_procesos_en_espera_a_io(socket, pid);
    liberar_buffer(buffer);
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

t_io* buscar_io_por_nombre(char* nombre_io) {
    bool es_el_io(void* ptr) {
        t_io* io = (t_io*) ptr;
        return strcmp(io->nombre_io, nombre_io) == 0;
    }
    return list_find(lista_io, es_el_io);
}

t_io* buscar_io_por_socket(int socket) {
    bool es_el_io(void* ptr) {
        t_io* io = (t_io*) ptr;
        return io->socket == socket;
    }
    return list_find(lista_io, es_el_io);
}
