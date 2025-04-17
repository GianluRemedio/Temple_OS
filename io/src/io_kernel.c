#include "../includes/io_kernel.h"

void atender_io_kernel(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_io_fd); //este
		switch (cod_op) {
		case MENSAJE:
        //
			break;
		case PAQUETE:
        //
			break;
		case -1:
			log_error(io_logger, "DESCONEXION DE KERNEL.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(io_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}