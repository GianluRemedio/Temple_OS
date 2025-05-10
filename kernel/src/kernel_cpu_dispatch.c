#include "../includes/kernel_cpu_dispatch.h"

void atender_kernel_cpu_dispatch(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_dispatch_fd);
		switch (cod_op) {
		case ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL:
		recibir_nombre_dispatch(cl_dispatch_fd);
		case -1:
			log_error(kernel_logger, "DESCONEXION CPU-DISPATCH");
			salida = 0;
			//exit(EXIT_FAILURE);
			break;
		default:
			log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}
void recibir_nombre_dispatch(int socket) {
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
}