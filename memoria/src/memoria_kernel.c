#include "../includes/memoria_kernel.h"


char* obtener_instruccion_memoria(int pid, int program_counter){  //program_counter puntero del número de instruccion del hilo

    char* instruccion = strdup("NOOP");
    return instruccion;

}

void atender_memoria_kernel(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_kernel_fd);
		switch (cod_op) {
		case -1:
			log_error(memoria_logger, "DESCONEXION DE KERNEL.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		      case OBTENER_INSTRUCCION: {
                log_info(memoria_logger, "Solicitud de instrucción recibida.");
                t_buffer* buffer = recibir_buffer(cl_kernel_fd);
                if (buffer == NULL) {
                   log_error(memoria_logger, "Error al recibir el buffer de solicitud.");
                   break;
                 }
                int pid = extraer_int(buffer);
                int program_counter = extraer_int(buffer);
                log_info(memoria_logger, "Recibido PID: %d, PC: %d", pid, program_counter);

                char* instruccion = obtener_instruccion_memoria(pid, program_counter);
                log_info(memoria_logger, "Instrucción obtenida: %s", instruccion);
                t_buffer* buffer_respuesta = crear_buffer();
                agregar_string_a_buffer(buffer_respuesta, instruccion);
                
                // enviar_buffer(cl_kernel_fd, buffer_respuesta);  AGREGAR ESTA FUNCION

                liberar_buffer(buffer);
                liberar_buffer(buffer_respuesta);
                free(instruccion);
                break;
            }
		default:
			log_warning(memoria_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}