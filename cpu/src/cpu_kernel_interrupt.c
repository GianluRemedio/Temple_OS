#include "../includes/cpu_kernel_interrupt.h"

void atender_cpu_kernel_interrupt(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(socket_kernel_interrupt_fd);
		switch (cod_op) {
		case MENSAJE:
        //
			break;
		case PAQUETE:
        //
			break;
		case -1:
			log_error(cpu_logger, "DESCONEXION KERNEL - INTERRUPT.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(cpu_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}