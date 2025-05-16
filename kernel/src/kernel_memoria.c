#include "../includes/kernel_memoria.h"

void atender_kernel_memoria(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(memoria_fd);
		switch (cod_op) {
		case CONFIRMAR_INICIALIZACION:
			recibir_confirmacion_inicializacion(memoria_fd);
			break;
		case -1:
			log_error(kernel_logger, "DESCONEXION DE MEMORIA.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}

void pedido_de_inicializacion_de_proceso(t_pcb* pcb){
	t_buffer* buffer = crear_buffer();

	agregar_int_a_buffer(buffer, pcb->pid);
	agregar_int_a_buffer(buffer, pcb->tamanio);
	agregar_string_a_buffer(buffer, pcb->nombre_archivo_pseudocodigo);

	t_paquete* paquete = crear_paquete_con_codigo_de_operacion(INICIALIZAR_PROCESO, buffer);
	enviar_paquete(paquete, memoria_fd);
	liberar_paquete(paquete);
}

void recibir_confirmacion_inicializacion(int socket_memoria){
	t_buffer* buffer = recibir_buffer(socket_memoria);
	int confirmacion = extraer_int(buffer);
	if (confirmacion == 1) {
		log_info(kernel_logger, "Proceso inicializado correctamente en memoria.");
	} else {
		log_error(kernel_logger, "Error al inicializar el proceso en memoria.");
	}
	liberar_buffer(buffer);
}