#include "../includes/memoria_kernel.h"


char* obtener_instruccion_memoria(int pid, int program_counter){  //program_counter puntero del número de instruccion del hilo

    char* instruccion = strdup("NOOP");
    return instruccion;

}

void* atender_memoria_kernel(void* arg){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_kernel_fd);
		switch (cod_op) {
        case INICIALIZAR_PROCESO:
            recibir_creacion_proceso(cl_kernel_fd);
            break;
        case OBTENER_INSTRUCCION:
            obtener_instruccion(cl_kernel_fd);
            break;
		case -1:
			log_error(memoria_logger, "DESCONEXION DE KERNEL.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(memoria_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
    return NULL;
}

void obtener_instruccion(int socket_kernel){
    log_info(memoria_logger, "Solicitud de instrucción recibida.");
    t_buffer* buffer = recibir_buffer(socket_kernel);
    if (buffer == NULL) {
        log_error(memoria_logger, "Error al recibir el buffer de solicitud.");
        return;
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
}

void recibir_creacion_proceso(int socket_kernel) {
    t_buffer* buffer = recibir_buffer(socket_kernel);
    int pid = extraer_int(buffer);
    int tamanio = extraer_int(buffer);
    char* nombre_archivo_pseudocodigo = extraer_string(buffer);

    //?fijense que tienen que chekear si tiene suficiente espacio para el proceso, y en base a eso manda a kernel si puede o no inicializar el proceso
    crear_proceso_memoria(pid, tamanio); // Reservar espacio en Memoria
    liberar_buffer(buffer);
}

void crear_proceso_memoria(int pid, int tamanio) {

    t_proceso_memoria* nuevo_proceso = malloc(sizeof(t_proceso_memoria));
    nuevo_proceso->pid = pid;
    nuevo_proceso->tamanio = tamanio;
    nuevo_proceso->paginas = calcular_paginas_necesarias(tamanio);


    log_info(memoria_logger, "Proceso %d asignado %d páginas.", pid, nuevo_proceso->paginas);

    log_info(memoria_logger, "## PID: %d - Proceso Creado - Tamaño: %d", pid, tamanio);
    list_add(lista_procesos_memoria, nuevo_proceso); // Agregar proceso a la lista global
}

int calcular_paginas_necesarias(int tamanio_proceso) {
    // Tamaño de la página en bytes (ajustar según sea necesario)
    return (tamanio_proceso + TAM_PAGINA - 1) / TAM_PAGINA;  // ceil()
}

