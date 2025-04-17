#include "../includes/kernel_cpu_dispatch.h"

void atender_kernel_cpu_dispatch(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_dispatch_fd); 
		switch (cod_op) {
		case MENSAJE:
		//
			break;
		case PAQUETE:
		//
			break;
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