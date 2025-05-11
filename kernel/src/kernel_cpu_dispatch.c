#include "../includes/kernel_cpu_dispatch.h"

void* atender_kernel_cpu_dispatch(void* arg){
    int fd_dispatch = *(int*)arg;
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(fd_dispatch);
		switch (cod_op) {

		case ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL:
		recibir_nombre_dispatch(fd_dispatch);
        break;

		case -1:
			log_error(kernel_logger, "DESCONEXION CPU-DISPATCH");
			salida = 0;
			//exit(EXIT_FAILURE);
			break;
		default:
			log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
    return NULL;
}
void recibir_nombre_dispatch(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con nombre de CPU.");
        return;
    }

    char* nombre_dispatch = extraer_string(buffer);

    // Buscar el IO correspondiente por socket
    bool fd_correspondiente(void* ptr) {
        t_cpu* cpu = (t_cpu*) ptr;
        return cpu->socket_dispatch == socket;
    }

    t_cpu* cpu_encontrado = list_find(lista_cpu, fd_correspondiente);
    if (cpu_encontrado != NULL) {
        cpu_encontrado->nombre_cpu = strdup(nombre_dispatch);
        cpu_encontrado->logger_cpu = log_create(string_from_format("./%s.log", cpu_encontrado->nombre_cpu), cpu_encontrado->nombre_cpu, 1, LOG_LEVEL_INFO);
    }
    log_info(cpu_encontrado->logger_cpu, "Nombre recibido y registrado: %s", cpu_encontrado->nombre_cpu);
    free(nombre_dispatch);
    liberar_buffer(buffer);
}void* atender_kernel_cpu_dispatch(void* arg){
    int fd_dispatch = *(int*)arg;
    bool salida = true;
    while (salida) {
        int cod_op = recibir_operacion(fd_dispatch);
        switch (cod_op) {

        case ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL:
            recibir_nombre_dispatch(fd_dispatch);
            break;

        case -1:
            log_error(kernel_logger, "DESCONEXION CPU-DISPATCH");
            salida = false;
            break;
        default:
            log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
            break;
        }
    }
    return NULL;
}

void recibir_nombre_dispatch(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con nombre de CPU.");
        return;
    }

    char* nombre_dispatch = extraer_string(buffer);

    // Buscar el IO correspondiente por socket
    bool fd_correspondiente(void* ptr) {
        t_cpu* cpu = (t_cpu*) ptr;
        return cpu->socket_dispatch == socket;
    }

    t_cpu* cpu_encontrado = list_find(lista_cpu, fd_correspondiente);
    if (cpu_encontrado != NULL) {
        cpu_encontrado->nombre_cpu = strdup(nombre_dispatch);
        cpu_encontrado->logger_cpu = log_create(string_from_format("./%s.log", cpu_encontrado->nombre_cpu), cpu_encontrado->nombre_cpu, 1, LOG_LEVEL_INFO);
        log_info(cpu_encontrado->logger_cpu, "Nombre recibido y registrado: %s", cpu_encontrado->nombre_cpu);
    } else {
        log_error(kernel_logger, "No se encontró el CPU correspondiente al socket.");
    }
    free(nombre_dispatch);
    liberar_buffer(buffer);
}