#include "../includes/cpu_kernel_dispatch.h"

void atender_cpu_kernel_dispatch(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(socket_kernel_dispatch_fd);
		switch (cod_op) {
		case MENSAJE:
		//
			break;
		case PAQUETE:
		//
			break;
		case -1:
			log_error(cpu_logger, "DESCONEXION KERNEL-DISPATCH");
			salida = 0;
			//exit(EXIT_FAILURE);
			break;
		default:
			log_warning(cpu_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}