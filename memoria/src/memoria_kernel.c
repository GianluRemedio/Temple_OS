#include "../includes/memoria_kernel.h"


char* obtener_instruccion_memoria(int pid, int program_counter){  //program_counter puntero del número de instruccion del hilo

    char* instruccion = strdup("NOOP");
    return instruccion;

}

void* atender_memoria_kernel(void* arg){
	bool salida = 1;
    
    t_kernel_args* args = (t_kernel_args*)arg;
    int cod_op = args->cod_op;
    free(args);
    bool desactivar_arg = false;
	while (salida) {
        if(desactivar_arg) cod_op = recibir_operacion(cl_kernel_fd);//es para que no siga ciclando con el primer cod_op que recibe como args->cod_op, de esta manera espera a recibir otro :)
        log_info(memoria_log_debug, "Código de operación recibido: %d", cod_op);
		switch (cod_op) {
        case INICIALIZAR_PROCESO:
            log_info(memoria_logger, "Solicita crear proceso.");    
            recibir_creacion_proceso(cl_kernel_fd);
            desactivar_arg=true;
            break;
        case OBTENER_INSTRUCCION:
            obtener_instruccion(cl_kernel_fd);
            desactivar_arg=true;
            break;
        case FINALIZAR_PROCESO:
        log_info(memoria_logger, "Solicita finalizar proceso.");
        recibir_finalizacion_proceso(cl_kernel_fd);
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

    liberar_buffer(buffer);
    //?fijense que tienen que chekear si tiene suficiente espacio para el proceso, y en base a eso manda a kernel si puede o no inicializar el proceso
    // crear_proceso_memoria(pid, tamanio); // Reservar espacio en Memoria
    if (hay_espacio_suficiente(tamanio)) {
        crear_proceso_memoria(pid, tamanio);  // Reservar espacio si hay suficiente
        respuesta = 1;
    } else {
        respuesta = 0;
        log_error(memoria_logger, "No hay suficiente espacio para el proceso %d.", pid);
    }
    enviarRespuestaInicializacionProceso(respuesta, pid);
}

t_proceso_memoria* crear_proceso_memoria(int pid, int tamanio) {
    t_proceso_memoria* nuevo_proceso = malloc(sizeof(t_proceso_memoria));
    nuevo_proceso->pid = pid;
    nuevo_proceso->tamanio = tamanio;
    nuevo_proceso->paginas = calcular_paginas_necesarias(tamanio);
    nuevo_proceso->tabla_paginas = list_create();
    nuevo_proceso->niveles_tablas = list_create();  //  Inicializa lista de páginas asignadas

    inicializar_tablas_paginacion(nuevo_proceso);
    // Buscar páginas libres y asignarlas
    int paginas_asignadas = 0;
    for (int i = 0; i < TAM_MEMORIA / TAM_PAGINA && paginas_asignadas < nuevo_proceso->paginas; i++) {
        if (tabla_paginas[i].libre) {
            tabla_paginas[i].libre = false;
            list_add(nuevo_proceso->tabla_paginas, &tabla_paginas[i]);
            asignar_pagina_a_tabla(nuevo_proceso, i, paginas_asignadas);
            paginas_asignadas++;
        }
    }

    //  Si no se asignaron todas las páginas, cancelamos la creación
    if (list_size(nuevo_proceso->tabla_paginas) < nuevo_proceso->paginas) {
        log_error(memoria_logger, "Error: No se pudo asignar todas las páginas al proceso %d.", pid);
        liberar_proceso_memoria(nuevo_proceso);
        return NULL;
    }
    log_info(memoria_logger, "Proceso %d creado con %d páginas. Ocupa %d bytes en memoria.",
        pid, nuevo_proceso->paginas, obtener_tamanio_proceso(nuevo_proceso));

    list_add(lista_procesos_memoria, nuevo_proceso);  // Agregar a lista de procesos
    mostrar_barra_memoria();
    return nuevo_proceso;
}


void enviarRespuestaInicializacionProceso(int respuesta, int pid) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, respuesta);
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMAR_INICIALIZACION, buffer);
    enviar_paquete(paquete, cl_kernel_fd);
    liberar_paquete(paquete);
}
void enviarRespuestaFinalizacionProceso(int respuesta) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, respuesta);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMAR_FINALIZACION, buffer);
    enviar_paquete(paquete, cl_kernel_fd);
    liberar_paquete(paquete);
}
