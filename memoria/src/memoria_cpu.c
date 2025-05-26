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
    for (int i = 0; i < list_size(lista_procesos_memoria); i++) {
        t_proceso_memoria* proceso = list_get(lista_procesos_memoria, i);
        if (proceso->pid == pid) {
            // Verifica que el program_counter sea válido
            if (program_counter >= 0 && program_counter < list_size(proceso->instrucciones)) {
                char* instruccion = list_get(proceso->instrucciones, program_counter);
                return strdup(instruccion); // Devuelve una copia para que el llamador la libere
            } else {
                log_error(memoria_logger, "Program Counter fuera de rango para PID %d, pc %d", pid, program_counter);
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