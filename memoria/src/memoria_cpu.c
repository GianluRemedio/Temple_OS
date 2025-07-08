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
        log_info(memoria_logger, "Solicitud de lectura recibida.");
        leer_memoria(fd_cpu);
        break;
        case ESCRIBIR_MEMORIA:
            log_info(memoria_logger, "Solicitud de escritura recibida.");
            int resultado=escribir_memoria(fd_cpu);
            if(resultado==1){
                t_buffer* buffer=crear_buffer();
                t_paquete* paquete=crear_paquete_con_codigo_de_operacion(RESPUESTA_ESCRITURA_OK, buffer);
                enviar_paquete(paquete, fd_cpu);
                log_debug(memoria_log_debug,"Confirmacion de escritura enviada");
                liberar_paquete(paquete);
            }
            else{
                t_buffer* buffer=crear_buffer();
                t_paquete* paquete=crear_paquete_con_codigo_de_operacion(RESPUESTA_ESCRITURA_ERROR, buffer);
                enviar_paquete(paquete, fd_cpu);
                log_debug(memoria_log_debug,"Mensaje de fallo al escribir enviado");
                liberar_paquete(paquete);
            }
        break;
        case SOLICITAR_MARCO:
            log_info(memoria_logger, "Solicitud de marco recibida desde CPU.");
            manejar_solicitud_marco(fd_cpu);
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
         cod_op = recibir_operacion(fd_cpu);//? me parece que esto no va
	}
	return NULL;
}

void mostrar_cpus_conectadas() {
    log_info(memoria_logger, "------ CPUs Conectadas ------");

    for (int i = 0; i < list_size(lista_cpus); i++) {
        t_cpu_conectada* cpu = list_get(lista_cpus, i);
        log_info(memoria_logger, "Nombre CPU: %s | FD=%d", cpu->nombre_cpu, cpu->fd_cpu);
    }

    log_info(memoria_logger, "------------------------------");
}
void recibir_nombre(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(memoria_logger, " Error al recibir buffer con nombre de CPU.");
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
        log_info(memoria_logger, " Nombre recibido para CPU FD=%d: %s", cpu_encontrada->fd_cpu, cpu_encontrada->nombre_cpu);
    } else {
        log_error(memoria_logger, " No se encontró la CPU correspondiente para FD: %d", socket);
    }

    free(nombre_cpu);  //  Liberar el string después de copiarlo
    liberar_buffer(buffer);
    mostrar_cpus_conectadas();
    enviar_variables_para_traduccion_de_direcciones(socket);
}

void enviar_variables_para_traduccion_de_direcciones(int socket){
    t_buffer* buffer=crear_buffer();
    agregar_int_a_buffer(buffer, CANTIDAD_NIVELES);
    agregar_int_a_buffer(buffer, ENTRADAS_POR_TABLA);
    agregar_int_a_buffer(buffer, TAM_PAGINA);
    t_paquete* paquete=crear_paquete_con_codigo_de_operacion(VARIABLES_PARA_CALCULO_DIRECCIONES, buffer);
    enviar_paquete(paquete, socket);
    log_debug(memoria_log_debug,"envie variables para traduccion de direcciones, niveles=%d, entradas=%d,tam_pagina=%d",CANTIDAD_NIVELES,ENTRADAS_POR_TABLA,TAM_PAGINA);
    liberar_paquete(paquete);
    return;
}

void obtener_instruccion(int socket_cpu){
    log_info(memoria_logger, "Solicitud de instrucción recibida.");
    t_buffer* buffer = recibir_buffer(socket_cpu);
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

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FETCH_INSTRUCCION_RESPUESTA, buffer_respuesta);
    enviar_paquete(paquete, socket_cpu);
    log_info(memoria_logger, "Instrucción enviada a la CPU FD=%d: %s", socket_cpu, instruccion);
    liberar_paquete(paquete);

    liberar_buffer(buffer);

    free(instruccion);
}


char* obtener_instruccion_memoria(int pid, int program_counter) {
    // Busca el proceso por PID
    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    // Verifica que el program_counter sea válido
    if(proceso==NULL){
        return strdup(""); // Devuelve string vacío si no hay proceso con ese pid
    }
    if (program_counter >= 0 && program_counter < list_size(proceso->instrucciones)) {
        char* instruccion = list_get(proceso->instrucciones, program_counter);
        return strdup(instruccion); // Devuelve una copia para que el llamador la libere
    } else {
        log_error(memoria_logger, "Program Counter fuera de rango para PID %d, pc %d", pid, program_counter);
        return strdup(""); // Devuelve string vacío si no hay instrucción
    }
    return strdup(""); // Devuelve string vacío si no se encuentra el proceso
}
void log_instrucciones(t_list* instrucciones) {
    for (int i = 0; i < list_size(instrucciones); i++) {
        char* instruccion = list_get(instrucciones, i);
        log_info(memoria_logger, "Instrucción %d: %s", i, instruccion);
    }
}

void leer_memoria(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(memoria_logger, "Error al recibir el buffer de solicitud.");
        return;
    }

    int pid = extraer_int(buffer);
    int direccion_fisica = extraer_int(buffer);
    int tamanio = extraer_int(buffer);
    liberar_buffer(buffer);

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error(memoria_logger, "PID %d no encontrado", pid);
        enviar_error_lectura(socket);
        return;
    }

    if (direccion_fisica < 0 || direccion_fisica + tamanio > TAM_MEMORIA) {
        log_error(memoria_logger, "Acceso fuera de rango en lectura. PID %d", pid);
        enviar_error_lectura(socket);
        return;
    }

    char* contenido = malloc(tamanio + 1);
    pthread_mutex_lock(&mutex_memoria_usuario);
    memcpy(contenido, memoria_usuario + direccion_fisica, tamanio);
    pthread_mutex_unlock(&mutex_memoria_usuario);
    contenido[tamanio] = '\0';

    log_info(memoria_logger, "PID: %d - Lectura - Dirección Física: %d - Valor: %s", pid, direccion_fisica, contenido);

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
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(memoria_logger, "Error al recibir el buffer de solicitud.");
        return 0;
    }
    int pid = extraer_int(buffer);
    int direccion_fisica = extraer_int(buffer);
    char* datos = extraer_string(buffer);

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error(memoria_logger, "PID %d no encontrado", pid);
        return 0;
    }

    int tamanio = strlen(datos) + 1;  // incluye '\0'
    if (direccion_fisica < 0 || direccion_fisica + tamanio > TAM_MEMORIA) {
        log_error(memoria_logger, "Acceso fuera de rango en escritura. PID %d", pid);
        return 0;
    }

    pthread_mutex_lock(&mutex_memoria_usuario);
    memcpy(memoria_usuario + direccion_fisica, datos, tamanio);
    pthread_mutex_unlock(&mutex_memoria_usuario);
    log_info(memoria_logger, "PID: %d - Escritura - Dirección Física: %d - Valor: %s", pid, direccion_fisica, datos);
    return 1;
}

void manejar_solicitud_marco(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) {
        log_error(memoria_logger, "Error al recibir buffer de solicitud de marco.");
        return;
    }

    int pid = extraer_int(buffer);
    int niveles = extraer_int(buffer);

    int* entradas = malloc(sizeof(int) * niveles);
    if (!entradas) {
        log_error(memoria_logger, "Error al reservar memoria para entradas.");
        liberar_buffer(buffer);
        return;
    }

    for (int i = 0; i < niveles; i++) {
        entradas[i] = extraer_int(buffer);
    }
    liberar_buffer(buffer);

    t_proceso_memoria* proceso = buscar_proceso_por_pid(pid);
    if (!proceso) {
        log_error(memoria_logger, "No se encontró el proceso con PID %d", pid);
        enviar_marco(-1, socket);
        free(entradas);
        return;
    }

    log_debug(memoria_log_debug, "PID %d - Tabla raíz: %s", pid, proceso->tabla_raiz ? "OK" : "NULL");

    t_tabla_paginas* tabla_actual = proceso->tabla_raiz;

    for (int nivel = 0; nivel < niveles - 1; nivel++) {
        int idx = entradas[nivel];

        if (!tabla_actual) {
            log_error(memoria_logger, "tabla_actual es NULL en nivel %d para PID %d", nivel, pid);
            enviar_marco(-1, socket);
            free(entradas);
            return;
        }

        if (!tabla_actual->entradas) {
            log_error(memoria_logger, "tabla_actual->entradas es NULL en nivel %d para PID %d", nivel, pid);
            enviar_marco(-1, socket);
            free(entradas);
            return;
        }

        int size = list_size(tabla_actual->entradas);
        log_debug(memoria_log_debug, "Nivel %d - idx: %d, size: %d", nivel, idx, size);

        if (idx < 0 || idx >= size) {
            log_error(memoria_logger, "Índice fuera de rango en nivel %d para PID %d", nivel, pid);
            enviar_marco(-1, socket);
            free(entradas);
            return;
        }

        t_entrada_tabla* entrada = list_get(tabla_actual->entradas, idx);
        if (!entrada) {
            log_error(memoria_logger, "Entrada NULL en nivel %d para PID %d", nivel, pid);
            enviar_marco(-1, socket);
            free(entradas);
            return;
        }

        if (!entrada->presente) {
            log_error(memoria_logger, "Entrada no presente en nivel %d para PID %d", nivel, pid);
            enviar_marco(-1, socket);
            free(entradas);
            return;
        }

        if (!entrada->referencia.siguiente_tabla) {
            log_error(memoria_logger, "Tabla siguiente NULL en nivel %d para PID %d", nivel, pid);
            enviar_marco(-1, socket);
            free(entradas);
            return;
        }

        tabla_actual = entrada->referencia.siguiente_tabla;
        sumar_acceso_tablas(proceso);
    }

    int idx_final = entradas[niveles - 1];

    if (!tabla_actual) {
        log_error(memoria_logger, "tabla_actual es NULL en nivel final para PID %d", pid);
        enviar_marco(-1, socket);
        free(entradas);
        return;
    }

    if (!tabla_actual->entradas) {
        log_error(memoria_logger, "tabla_actual->entradas es NULL en nivel final para PID %d", pid);
        enviar_marco(-1, socket);
        free(entradas);
        return;
    }

    int size_final = list_size(tabla_actual->entradas);
    log_debug(memoria_log_debug, "Nivel final - idx: %d, size: %d", idx_final, size_final);

    if (idx_final < 0 || idx_final >= size_final) {
        log_error(memoria_logger, "Índice fuera de rango en nivel final para PID %d", pid);
        enviar_marco(-1, socket);
        free(entradas);
        return;
    }

    t_entrada_tabla* entrada_final = list_get(tabla_actual->entradas, idx_final);
    if (!entrada_final || !entrada_final->presente || !entrada_final->es_ultimo_nivel) {
        log_error(memoria_logger, "Entrada final inválida o no presente para PID %d", pid);
        enviar_marco(-1, socket);
        free(entradas);
        return;
    }

    int marco = entrada_final->referencia.marco;
    log_info(memoria_logger, "## PID: %d - OBTENER MARCO - Página: %d - Marco: %d", pid, idx_final, marco);
    enviar_marco(marco, socket);
    free(entradas);
}


void enviar_marco(int marco, int socket) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, marco);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(RESPUESTA_MARCO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}
