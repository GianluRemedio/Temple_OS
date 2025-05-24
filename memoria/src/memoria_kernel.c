#include "../includes/memoria_kernel.h"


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
		case DESCONEXION:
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

    if (hay_espacio_suficiente(tamanio)) {
        crear_proceso_memoria(pid, tamanio, nombre_archivo_pseudocodigo);  // Reservar espacio si hay suficiente
        respuesta = 1;
    } else {
        respuesta = 0;
        log_error(memoria_logger, "No hay suficiente espacio para el proceso %d.", pid);
    }
    enviarRespuestaInicializacionProceso(respuesta, pid, nombre_archivo_pseudocodigo); //FALTA MANADAR EL NOMBRE DEL ARCHIVO
}

t_proceso_memoria* crear_proceso_memoria(int pid, int tamanio, char* nombre_archivo_pseudocodigo) {
    t_proceso_memoria* nuevo_proceso = malloc(sizeof(t_proceso_memoria));
    nuevo_proceso->pid = pid;
    nuevo_proceso->tamanio = tamanio;
    nuevo_proceso->paginas = calcular_paginas_necesarias(tamanio);
    nuevo_proceso->tabla_paginas = list_create();
    nuevo_proceso->niveles_tablas = list_create();  //  Inicializa lista de páginas asignadas
    nuevo_proceso->nombre_archivo_pseudocodigo = strdup(nombre_archivo_pseudocodigo);
    nuevo_proceso->instrucciones = obtener_instrucciones_proceso(nombre_archivo_pseudocodigo);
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


void enviarRespuestaInicializacionProceso(int respuesta, int pid, char* nombre_archivo_pseudocodigo) {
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

t_list* obtener_instrucciones_proceso(char* nombre_archivo_pseudocodigo) {
    t_list* instrucciones = list_create();
   FILE* archivo = fopen("/home/utnso/tp-2025-1c-Temple-OS-2/utils/src/instrucciones.txt", "r");


    if (archivo == NULL) {
        log_error(memoria_logger, "No se pudo abrir el archivo de instrucciones: %s", nombre_archivo_pseudocodigo);
        return instrucciones; 
    }
  
    char* linea = NULL;
    size_t len = 0;
    while(getline(&linea, &len, archivo) != -1) {
        // Se elimina el carácter de nueva línea, si existe
        size_t largo = strlen(linea);
        if (largo > 0 && linea[largo - 1] == '\n') {
            linea[largo - 1] = '\0';
        }
        list_add(instrucciones, strdup(linea));
    }
    free(linea);
    fclose(archivo);
     
    log_instrucciones(instrucciones);
    return instrucciones;
}

char* obtener_instruccion_memoria(int pid, int program_counter) {
    // Busca el proceso por PID
    for (int i = 0; i < list_size(lista_procesos_memoria); i++) {
        t_proceso_memoria* proceso = list_get(lista_procesos_memoria, i);
        if (proceso->pid == pid) {
            // Verifica que el program_counter sea válido
            if (program_counter >= 0 && program_counter < list_size(proceso->instrucciones)) {
                char* instruccion = list_get(proceso->instrucciones, program_counter);
                return strdup(instruccion); // Devuelve una copia para que el llamador la libere
            } else {
                log_error(memoria_logger, "Program Counter fuera de rango para PID %d", pid);
                return strdup(""); // Devuelve string vacío si no hay instrucción
            }
        }
    }
    log_error(memoria_logger, "No se encontró el proceso con PID %d", pid);
    return strdup(""); // Devuelve string vacío si no se encuentra el proceso
}
void log_instrucciones(t_list* instrucciones) {
    for (int i = 0; i < list_size(instrucciones); i++) {
        char* instruccion = list_get(instrucciones, i);
        log_info(memoria_logger, "Instrucción %d: %s", i, instruccion);
    }
}