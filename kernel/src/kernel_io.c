#include "../includes/kernel_io.h"

void recibir_nombre_io(int socket) {
	t_buffer* buffer= recibir_buffer(socket);
	char* nombre_io = extraer_string(buffer);
	log_info(kernel_log_debug, "El nombre del io es: %s", nombre_io);
	liberar_buffer(buffer);
}

void atender_kernel_io(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_io_fd);
		//todo: ver si hay que poner aca esta linea: *t_buffer buffer= recibir_buffer(socket); , ya que creo que todos los llamados lo utilizan
		switch (cod_op) {
		case MENSAJE:
        //
			break;
		case PAQUETE:
        //
		case ENVIAR_NOMBRE_DE_IO_A_KERNEL:
			recibir_nombre_io(cl_io_fd);
		//
			break;
		case -1:
			log_error(kernel_logger, "DESCONEXION DE IO.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}

