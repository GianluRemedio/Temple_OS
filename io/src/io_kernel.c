#include "../includes/io_kernel.h"

void * atender_io_kernel() {
    bool salida = true;
    while (salida) {
        int cod_op = recibir_operacion(cl_io_fd);
        switch (cod_op) {
            case BLOQUEAR_DISPOSITIVO_IO:
                recibir_bloqueo(cl_io_fd);
                break;
            case DESCONEXION:
                log_error(io_logger, "Desconectado del Kernel.");
                salida = false;
                break;
            default:
                log_warning(io_logger, "Operación desconocida recibida. %d", cod_op);
                break;
        }
    }
    return NULL;
}

void enviar_nombre_a_kernel() {
    t_buffer* buffer = crear_buffer();
    agregar_string_a_buffer(buffer, nombre_io);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(ENVIAR_NOMBRE_DE_IO_A_KERNEL, buffer);
    enviar_paquete(paquete, cl_io_fd);
    liberar_paquete(paquete);

    log_info(io_log_debug, "Nombre del IO enviado al Kernel: %s", nombre_io);
}

void recibir_bloqueo(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(io_logger, "Error al recibir datos de bloqueo.");
        return;
    }

    int pid = extraer_int(buffer);
    int tiempo_bloqueo = extraer_int(buffer);

    // Log obligatorio
    log_info(io_logger, "## PID: %d - Inicio de IO - Tiempo: %d", pid, tiempo_bloqueo);

    usleep(tiempo_bloqueo*1000);// Simula el bloqueo del IO
    //TODO: VER SI EL SLEEP DEBE SER DIRECTAMENTE EL TIEMPO DE BLOQUEO O SI SE DEBE MULTIPLICAR POR 1000
    // Enviar confirmación de fin de IO
    log_info(io_logger, "## PID: %d - Fin de IO", pid);
    enviar_fin_io(socket, pid);

    liberar_buffer(buffer);

}

void enviar_fin_io(int socket, int pid) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FIN_IO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}
