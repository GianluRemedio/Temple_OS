#include "../includes/memoria_kernel.h"


void* atender_memoria_kernel(void* arg){
	bool salida = 1;

    t_kernel_args* args = (t_kernel_args*)arg;
    int cod_op = args->cod_op;
    int socker_kernel_fd = args->socket_kernel;
    free(args);
    bool desactivar_arg = false;
	while (salida) {

        if(desactivar_arg) cod_op = recibir_operacion(socker_kernel_fd);//es para que no siga ciclando con el primer cod_op que recibe como args->cod_op, de esta manera espera a recibir otro :)

		switch (cod_op) {
        case INICIALIZAR_PROCESO:
            usleep(RETARDO_MEMORIA* 1000); // Convertir a microsegundos
            //log_info_seguro(memoria_logger, "Solicita crear proceso.");
            recibir_creacion_proceso(socker_kernel_fd);
            desactivar_arg=true;
            break;
        case FINALIZAR_PROCESO:
            usleep(RETARDO_MEMORIA* 1000); // Convertir a microsegundos
            //log_info_seguro(memoria_logger, "Solicita finalizar proceso.");
            recibir_finalizacion_proceso(socker_kernel_fd);
            desactivar_arg=true;
            break;
        case SUSPENDER_PROCESO:
        usleep(RETARDO_MEMORIA* 1000);
            //log_info_seguro(memoria_logger, "Solicita suspender proceso.");
            suspender_proceso(socker_kernel_fd);
            desactivar_arg=true;
            break;
        case DES_SUSPENDER_PROCESO:
        usleep(RETARDO_MEMORIA* 1000);
            //log_info_seguro(memoria_logger, "Solicita des-suspender proceso.");
            des_suspender_proceso(socker_kernel_fd);
            desactivar_arg=true;
            break;
        case MEMORY_DUMP:
        usleep(RETARDO_MEMORIA* 1000);
            //log_info_seguro(memoria_logger, "Solicita realizar un Memory dump.");
            realizar_memory_dump(socker_kernel_fd);
            desactivar_arg=true;
            break;
		case DESCONEXION:
			log_info_seguro(memoria_logger, "DESCONEXION DE KERNEL.");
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

void recibir_creacion_proceso(int socket_kernel) {
    t_buffer* buffer = recibir_buffer(socket_kernel);
    int pid = extraer_int(buffer);
    int tamanio = extraer_int(buffer);
    char* nombre_archivo_pseudocodigo = extraer_string(buffer);

    liberar_buffer(buffer);
    int respuesta=0;
    if (hay_espacio_suficiente(tamanio)) {
        t_proceso_memoria* proceso_nuevo=crear_proceso_memoria(pid, tamanio, nombre_archivo_pseudocodigo);  // Reservar espacio si hay suficiente
        if(proceso_nuevo!=NULL) respuesta = 1;
    } else {
        respuesta = 0;
        log_error_seguro(memoria_logger, "No hay suficiente espacio para el proceso %d.", pid);
    }
    enviarRespuestaInicializacionProceso(respuesta, pid, nombre_archivo_pseudocodigo, socket_kernel); //FALTA MANADAR EL NOMBRE DEL ARCHIVO
    free(nombre_archivo_pseudocodigo);
}

t_proceso_memoria* crear_proceso_memoria(int pid, int tamanio, char* nombre_archivo_pseudocodigo) {
    t_proceso_memoria* nuevo_proceso = malloc(sizeof(t_proceso_memoria));
    if (!nuevo_proceso) {
        log_error_seguro(memoria_logger, "No se pudo reservar memoria para el proceso %d", pid);
        return NULL;
    }

    nuevo_proceso->pid = pid;
    nuevo_proceso->tamanio = tamanio;
    nuevo_proceso->paginas = calcular_paginas_necesarias(tamanio);
    nuevo_proceso->nombre_archivo_pseudocodigo = strdup(nombre_archivo_pseudocodigo);
    nuevo_proceso->instrucciones = obtener_instrucciones_proceso(nombre_archivo_pseudocodigo);
    if (nuevo_proceso->instrucciones == NULL || list_size(nuevo_proceso->instrucciones) == 0) {
    log_error_seguro(memoria_logger, "No se pudieron cargar instrucciones para el proceso %d", pid);
    free(nuevo_proceso->nombre_archivo_pseudocodigo);
    free(nuevo_proceso);
    return NULL;
}

    nuevo_proceso->accesos_tablas = 0;
    nuevo_proceso->cant_swap_out = 0;
    nuevo_proceso->cant_swap_in = 0;
    nuevo_proceso->escrituras_memoria = 0;
    nuevo_proceso->instrucciones_solicitadas = 0;
    nuevo_proceso->lecturas_memoria = 0;
    nuevo_proceso->base_para_swap=-1;
    inicializar_tablas_paginacion(nuevo_proceso);

    int paginas_asignadas = 0;

    pthread_mutex_lock(&mutex_tabla_paginas);
    asignar_marcos_a_proceso(nuevo_proceso->tabla_raiz, &paginas_asignadas, nuevo_proceso->paginas);
    bool exito = (paginas_asignadas >= nuevo_proceso->paginas);
    pthread_mutex_unlock(&mutex_tabla_paginas);

    if (!exito) {
        log_error_seguro(memoria_logger, "no se pudo asignar todos los marcos al proceso");
        liberar_proceso_memoria(nuevo_proceso, FINALIZAR_PROCESO);
        return NULL;
    }

    pthread_mutex_lock(&mutex_lista_procesos);
    list_add(lista_procesos_memoria, nuevo_proceso);
    pthread_mutex_unlock(&mutex_lista_procesos);

    return nuevo_proceso;
}


void enviarRespuestaInicializacionProceso(int respuesta, int pid, char* nombre_archivo_pseudocodigo, int socket_kernel) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, respuesta);
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMAR_INICIALIZACION, buffer);
    enviar_paquete(paquete, socket_kernel);
    liberar_paquete(paquete);
}
void enviarRespuestaFinalizacionProceso(int respuesta, int socket_kernel) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, respuesta);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMAR_FINALIZACION, buffer);
    enviar_paquete(paquete, socket_kernel);
    liberar_paquete(paquete);
}

t_list* obtener_instrucciones_proceso(char* nombre_archivo_pseudocodigo) {
    t_list* instrucciones = list_create();
    //nombre_archivo_pseudocodigo = string_from_format("%s.txt", nombre_archivo_pseudocodigo);
    //esto es para pruebas, en realidad hay que usar para la ruta la variable
    // char* ruta_completa = string_from_format("../utils/scripts/%s", nombre_archivo_pseudocodigo);
    // printf("Ruta construida: %s\n", ruta_completa);

    char* ruta_completa = string_from_format("%s%s",PATH_INSTRUCCIONES, nombre_archivo_pseudocodigo);
    FILE* archivo = fopen(ruta_completa, "r");

    if (archivo == NULL) {
        log_error_seguro(memoria_logger, "No se pudo abrir el archivo de instrucciones: %s", ruta_completa);
        free(ruta_completa);
        return instrucciones;
    }

    char* linea = NULL;
    size_t len = 0;
    ssize_t read;

    while ((read = getline(&linea, &len, archivo)) != -1) {
        char* copia = strdup(linea);              // Copiamos la línea original
        string_trim_right(&copia);                // Trim seguro sobre la copia
        list_add(instrucciones, copia);           // Guardamos la copia limpia
    }

    free(linea);  // buffer de getline
    free(ruta_completa);
    fclose(archivo);
    //log_debug_seguro(memoria_logger,"CANTIDAD DE INSTRUCCIONES:%d",list_size(instrucciones));
    //log_instrucciones(instrucciones);
    return instrucciones;
}

void suspender_proceso(int socket_kernel) {
    t_buffer* buffer = recibir_buffer(socket_kernel);
    int pid = extraer_int(buffer);
    log_info_seguro(memoria_logger,"## PID: %d, < Swap OUT >", pid);
    liberar_buffer(buffer);

    int respuesta = swap_out(pid);
    confirmar_suspension(respuesta, socket_kernel);
}


void des_suspender_proceso(int socket_kernel) {
    t_buffer* buffer = recibir_buffer(socket_kernel);
    int pid = extraer_int(buffer);
    liberar_buffer(buffer);
    log_info_seguro(memoria_logger,"## PID: %d, < Swap IN >", pid);
    log_debug_seguro(memoria_logger,"todavia no pase el mutex para swapear");

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);

    log_debug_seguro(memoria_logger,"ya busque al proceso por el pid");

    if (proceso == NULL) {
        log_error_seguro(memoria_logger, "no existe proceso con ese pid");
        confirmar_des_suspension(0, pid, socket_kernel); // 0 = fracaso
        return;
    }

    if (proceso->paginas > paginas_libres) {
        log_info_seguro(memoria_logger, "no hay suficientes paginas libres para inicializar proceso %d", pid);
        confirmar_des_suspension(0, pid, socket_kernel); // 0 = fracaso
        return;
    }

    int respuesta = swap_in(pid);
    confirmar_des_suspension(respuesta, pid, socket_kernel); // 1 = éxito
}





void confirmar_suspension(int respuesta, int socket_kernel) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, respuesta);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMAR_SUSPENSION, buffer);
    enviar_paquete(paquete, socket_kernel);
    liberar_paquete(paquete);
}
void confirmar_des_suspension(int respuesta, int pid, int socket_kernel) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, respuesta);
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMAR_DES_SUSPENCION, buffer);
    enviar_paquete(paquete, socket_kernel);
    liberar_paquete(paquete);
}