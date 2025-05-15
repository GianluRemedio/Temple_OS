#include "../includes/memoria_cpu.h"

void atender_memoria_cpu(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_cpu_fd);
		switch (cod_op) {
		case FETCH_INSTRUCCION:
		enviar_instruccion(cl_cpu_fd);
		break;
		case -1:
			log_error(memoria_logger, "DESCONEXION DE CPU.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(memoria_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}

void enviar_instruccion(int socket_cpu) {
    log_info(memoria_logger, "Recibiendo solicitud de instrucción...");

    t_buffer* buffer = recibir_buffer(socket_cpu);
    int pc_recibido = extraer_int(buffer); // Obtener el PC
	int pid_recibido = extraer_int(buffer); // Obtener el PID
	//? CREO QUE FALTA LIBERAR EL BUFFER
	liberar_buffer(buffer);
    log_info(memoria_logger, "Buscando instrucción para PC=%d", pc_recibido);
    char* instruccion = obtener_instruccion_desde_kernel(pc_recibido, pid_recibido); // Obtener la instrucción FALTA FUNCIONAMIENTO

    t_buffer* buffer_respuesta = crear_buffer();
    agregar_string_a_buffer(buffer_respuesta, instruccion);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FETCH_INSTRUCCION_RESPUESTA, buffer_respuesta);
    enviar_paquete(paquete, socket_cpu);
    liberar_paquete(paquete);

    free(instruccion);
}

char* obtener_instruccion_desde_kernel(int pc, int pid) {
	log_info(memoria_logger, "Obteniendo instrucción desde Kernel para PID %d y PC %d", pid, pc);
	char* instruccion = strdup("NOOP"); // Simulación de la instrucción
	return instruccion;
}

