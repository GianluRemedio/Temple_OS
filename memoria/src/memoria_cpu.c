#include "../includes/memoria_cpu.h"

void* atender_memoria_cpu(void* arg){
    t_cpu_conectada* datos_cpu = (t_cpu_conectada*) arg;
    int fd_cpu = datos_cpu->fd_cpu;
    int cod_op = datos_cpu->cod_op_inicial;
	bool salida = 1;
	while (salida) { // Ahora espera reconexiones
		
		switch (cod_op) {
		case ENVIAR_NOMBRE_A_MEMORIA:
		recibir_nombre(fd_cpu);
		break;
		case FETCH_INSTRUCCION:
		enviar_instruccion(fd_cpu);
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
         cod_op = recibir_operacion(fd_cpu);
	}
	return NULL;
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