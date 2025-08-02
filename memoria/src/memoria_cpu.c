#include "../includes/memoria_cpu.h"

void* atender_memoria_cpu(void* arg){
    t_cpu_conectada* datos_cpu = (t_cpu_conectada*) arg;

    int fd_cpu = datos_cpu->fd_cpu;
    int cod_op = datos_cpu->cod_op_inicial;
	bool salida = 1;
	while (salida) { // Ahora espera reconexiones

		switch (cod_op) {
		case HANDSHAKE_C_M:
		recibir_nombre(fd_cpu);
		break;
		case FETCH_INSTRUCCION:
            usleep(RETARDO_MEMORIA* 1000); // Convertir a microsegundos
            obtener_instruccion(fd_cpu);
            break;
		break;
        case LEER_MEMORIA:
        usleep(RETARDO_MEMORIA* 1000);
        //log_info_seguro(memoria_logger, "Solicitud de lectura recibida.");
        leer_memoria(fd_cpu);
        break;
        case ESCRIBIR_MEMORIA:
        usleep(RETARDO_MEMORIA* 1000);
            log_debug_seguro(memoria_logger, "Solicitud de escritura recibida.");
            escribir_memoria(fd_cpu);
        break;
        case SOLICITAR_MARCO:
        usleep(RETARDO_MEMORIA* 1000);
            //log_info_seguro(memoria_logger, "Solicitud de marco recibida desde CPU.");
            manejar_solicitud_marco(fd_cpu);
        break;
		case -1:
			log_error_seguro(memoria_logger, "DESCONEXION DE CPU.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(memoria_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
         cod_op = recibir_operacion(fd_cpu);
	}

	return NULL;
}


void recibir_nombre(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(memoria_logger, " Error al recibir buffer con nombre de CPU.");
        return;
    }

    char* nombre_cpu = extraer_string(buffer);

    bool fd_correspondiente(void* ptr) {
        t_cpu_conectada* cpu = (t_cpu_conectada*) ptr;
        return cpu->fd_cpu == socket;  //  Buscar por `fd_cpu`
    }

    t_cpu_conectada* cpu_encontrada = list_find(lista_cpus, fd_correspondiente);
    if (cpu_encontrada != NULL) {
        cpu_encontrada->nombre_cpu = strdup(nombre_cpu);  //  Almacenar correctamente
        //log_info_seguro(memoria_logger, " Nombre recibido para CPU FD=%d: %s", cpu_encontrada->fd_cpu, cpu_encontrada->nombre_cpu);
    } else {
        log_error_seguro(memoria_logger, " No se encontró la CPU correspondiente para FD: %d", socket);
    }

    free(nombre_cpu);
    liberar_buffer(buffer);
    enviar_variables_para_traduccion_de_direcciones(socket);
}

void enviar_variables_para_traduccion_de_direcciones(int socket){
    t_buffer* buffer=crear_buffer();
    agregar_int_a_buffer(buffer, CANTIDAD_NIVELES);
    agregar_int_a_buffer(buffer, ENTRADAS_POR_TABLA);
    agregar_int_a_buffer(buffer, TAM_PAGINA);
    t_paquete* paquete=crear_paquete_con_codigo_de_operacion(VARIABLES_PARA_CALCULO_DIRECCIONES, buffer);
    enviar_paquete(paquete, socket);
    log_debug_seguro(memoria_logger,"envie variables para traduccion de direcciones, niveles=%d, entradas=%d,tam_pagina=%d",CANTIDAD_NIVELES,ENTRADAS_POR_TABLA,TAM_PAGINA);
    liberar_paquete(paquete);
    return;
}

void obtener_instruccion(int socket_cpu){
    //log_info_seguro(memoria_logger, "Solicitud de instrucción recibida.");
    t_buffer* buffer = recibir_buffer(socket_cpu);
    if (buffer == NULL) {
        log_error_seguro(memoria_logger, "Error al recibir el buffer de solicitud.");
        return;
    }
    int pid = extraer_int(buffer);
    int program_counter = extraer_int(buffer);
    //log_info_seguro(memoria_logger, "Recibido PID: %d, PC: %d", pid, program_counter);
    char* instruccion = obtener_instruccion_memoria(pid, program_counter);
    //log_info_seguro(memoria_logger, "Instrucción obtenida: %s", instruccion);
    t_buffer* buffer_respuesta = crear_buffer();
    agregar_string_a_buffer(buffer_respuesta, instruccion);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FETCH_INSTRUCCION_RESPUESTA, buffer_respuesta);

    enviar_paquete(paquete, socket_cpu);
    //log_info_seguro(memoria_logger, "Instrucción enviada a la CPU FD=%d: %s", socket_cpu, instruccion);
    //log_info_seguro(memoria_logger,"codigo operacion de que envie instruccion:%d", FETCH_INSTRUCCION_RESPUESTA);
    liberar_buffer(buffer);
    liberar_paquete(paquete);

    free(instruccion);
}


char* obtener_instruccion_memoria(int pid, int program_counter) {
    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (proceso == NULL) {
        return strdup("");
    }

    pthread_mutex_lock(&mutex_lista_procesos);
    proceso->instrucciones_solicitadas++;
    pthread_mutex_unlock(&mutex_lista_procesos);

    log_debug_seguro(memoria_logger,"VOY A VER SI EL PC QUE ME PASARON ES ADMISIBLE,PID:%d, PC:%d, CANTIDAD DE INSTRUCCIONES:%d",pid, program_counter,list_size(proceso->instrucciones));
    if (!proceso->instrucciones) {
        log_error_seguro(memoria_logger, "PID %d no tiene instrucciones cargadas", pid);
        return strdup("");
    }

    if (program_counter >= 0 && program_counter < list_size(proceso->instrucciones)) {
        log_debug_seguro(memoria_logger,"PID:%d, PC:%d. BUSCANDO INSTRUCCION", proceso->pid, program_counter);
        char* instruccion = list_get(proceso->instrucciones, program_counter);
        log_info_seguro(memoria_logger, "## PID: %d - Obtener instrucción: %d - Instrucción: %s", pid, program_counter, instruccion);
        return strdup(instruccion);
    } else {
        log_error_seguro(memoria_logger, "Program Counter fuera de rango para PID %d, pc %d", pid, program_counter);
        return strdup("");
    }
}

/*
void log_instrucciones(t_list* instrucciones) {
    for (int i = 0; i < list_size(instrucciones); i++) {
        char* instruccion = list_get(instrucciones, i);
        log_info_seguro(memoria_logger, "Instrucción %d: %s", i, instruccion);
    }
}
*/


void leer_memoria(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(memoria_logger, "Error al recibir el buffer de solicitud.");
        return;
    }

    int pid = extraer_int(buffer);
    int direccion_fisica = extraer_int(buffer);
    int tamanio = extraer_int(buffer);
    liberar_buffer(buffer);

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error_seguro(memoria_logger, "PID %d no encontrado", pid);
        enviar_error_lectura(socket);
        return;
    }
    proceso->lecturas_memoria++;

    if (direccion_fisica < 0 || direccion_fisica + tamanio > TAM_MEMORIA) {
        log_error_seguro(memoria_logger, "Acceso fuera de rango en lectura. PID %d", pid);
        enviar_error_lectura(socket);
        return;
    }

    char* contenido = malloc(tamanio + 1);
    pthread_mutex_lock(&mutex_memoria_usuario);
    memcpy(contenido, memoria_usuario + direccion_fisica, tamanio);
    pthread_mutex_unlock(&mutex_memoria_usuario);
    contenido[tamanio] = '\0';

    log_info_seguro(memoria_logger, "PID: %d - Lectura - Dirección Física: %d - Tamaño: %d", pid, direccion_fisica, tamanio);

    // Enviar respuesta
    t_buffer* respuesta = crear_buffer();
    agregar_string_a_buffer(respuesta, contenido);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RESPUESTA_LECTURA, respuesta);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
    free(contenido);
}

void enviar_error_lectura(int socket) {
    t_buffer* buffer = crear_buffer();
    agregar_string_a_buffer(buffer, "ERROR AL LEER LA MEMORIA");
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RESPUESTA_LECTURA, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}



int escribir_memoria(int socket) {
    log_debug_seguro(memoria_logger, "Al menos entro a escribir memoria");
    int resultado=0;
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error_seguro(memoria_logger, "Error al recibir el buffer de solicitud.");
        return 0;
    }
    int pid = extraer_int(buffer);
    int direccion_fisica = extraer_int(buffer);
    char* datos = extraer_string(buffer);
    log_debug_seguro(memoria_logger,"procedo a buscar el proceso por el pid que me llego:%d", pid);
    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error_seguro(memoria_logger, "PID %d no encontrado", pid);
        return 0;
    }
    log_debug_seguro(memoria_logger,"ya busque el proceso, voy a aumentar metrica de escrituras en memoria del proceso. \n escrituras actuales:%d", proceso->escrituras_memoria);
    proceso->escrituras_memoria++;
    log_debug_seguro(memoria_logger,"ya extraje el pid(%d), direccion(%d) y datos(%s), voy a calcular el tamaño",pid, direccion_fisica, datos);
    //log_warning(memoria_logger,"aumento escritura");
    int tamanio = strlen(datos);
    if (direccion_fisica < 0 || direccion_fisica + tamanio > TAM_MEMORIA) {
        log_error_seguro(memoria_logger, "Acceso fuera de rango en escritura. PID %d", pid);
        return 0;
    }
    log_debug_seguro(memoria_logger,"procedo a escribir los datos en el espacio de memorai usuario");
    pthread_mutex_lock(&mutex_memoria_usuario);
    memcpy(memoria_usuario + direccion_fisica, datos, tamanio);
    pthread_mutex_unlock(&mutex_memoria_usuario);

    resultado=1;
    log_info_seguro(memoria_logger, "PID: %d - Escritura - Dirección Física: %d - Tamaño: %d", pid, direccion_fisica, tamanio);
    t_buffer* buffer_respuesta=crear_buffer();
    agregar_int_a_buffer(buffer_respuesta,resultado);
    t_paquete* paquete_respuesta=crear_paquete_con_codigo_de_operacion(RESPUESTA_ESCRITURA, buffer_respuesta);
    enviar_paquete(paquete_respuesta, socket);
    log_debug_seguro(memoria_logger,"Confirmacion de escritura enviada");
    liberar_buffer(buffer);
    free(datos);
    liberar_paquete(paquete_respuesta);
    return 1;
}

void manejar_solicitud_marco(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) return;

    int pid = extraer_int(buffer);
    int niveles = extraer_int(buffer);
    int* entradas = malloc(sizeof(int) * niveles);
    for (int i = 0; i < niveles; i++) entradas[i] = extraer_int(buffer);
    liberar_buffer(buffer);

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        enviar_marco(-1, socket);
        free(entradas);
        return;
    }

    pthread_mutex_lock(&mutex_tabla_paginas);

    t_tabla_paginas* tabla_actual = proceso->tabla_raiz;
    for (int nivel = 0; nivel < niveles - 1; nivel++) {
        int idx = entradas[nivel];
        if (!tabla_actual || !tabla_actual->entradas || idx < 0 || idx >= list_size(tabla_actual->entradas)) {
            enviar_marco(-1, socket);
            log_error_seguro(memoria_logger,"fallo dentro de primer if para buscar marco. idx=%d, entradas=%d",idx, list_size(tabla_actual->entradas));
            pthread_mutex_unlock(&mutex_tabla_paginas);
            free(entradas);
            return;
        }

        t_entrada_tabla* entrada = list_get(tabla_actual->entradas, idx);
        sumar_acceso_tablas(proceso);

        if (!entrada || !entrada->presente || !entrada->referencia.siguiente_tabla) {
            enviar_marco(-1, socket);
            log_error_seguro(memoria_logger,"no existe entrada, no esta presente o no tiene referencia a siguiente tabla");
            pthread_mutex_unlock(&mutex_tabla_paginas);
            free(entradas);
            return;
        }

        tabla_actual = entrada->referencia.siguiente_tabla;
    }

    int idx_final = entradas[niveles - 1];
    if (!tabla_actual || !tabla_actual->entradas || idx_final < 0 || idx_final >= list_size(tabla_actual->entradas)) {
        enviar_marco(-1, socket);
        log_error_seguro(memoria_logger,"error en esta parte");
        pthread_mutex_unlock(&mutex_tabla_paginas);
        free(entradas);
        return;
    }

    t_entrada_tabla* entrada_final = list_get(tabla_actual->entradas, idx_final);

    sumar_acceso_tablas(proceso);

    if (!entrada_final || !entrada_final->presente || !entrada_final->es_ultimo_nivel) {
        log_error_seguro(memoria_logger,"fallo en la entrada final");
        enviar_marco(-1, socket);
        pthread_mutex_unlock(&mutex_tabla_paginas);
        free(entradas);
        return;
    }

    int marco = entrada_final->referencia.marco;
    pthread_mutex_unlock(&mutex_tabla_paginas);
    enviar_marco(marco, socket);
    free(entradas);
}



void enviar_marco(int marco, int socket) {
    log_debug_seguro(memoria_logger,"mando marco");
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, marco);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RESPUESTA_MARCO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}
