#include "../includes/kernel_cpu_interrupt.h"

void* atender_kernel_cpu_interrupt(void* arg){
    int fd_interrupt = *(int*)arg;
    free(arg);
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(fd_interrupt);
		switch (cod_op) {
		case ENVIAR_NOMBRE_DE_INTERRUPT_A_KERNEL:
		recibir_nombre_interrupt(fd_interrupt);
		break;
		case -1:
			log_error(kernel_logger, "DESCONEXION CPU - INTERRUPT.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}

return NULL;
}
void mostrar_cpus_registradas() {
    log_info(kernel_logger, "------ CPUs Registradas ------");

    for (int i = 0; i < list_size(lista_cpu); i++) {
        t_cpu* cpu = list_get(lista_cpu, i);
        log_info(kernel_logger, "CPU %d: Nombre=%s | Dispatch FD=%d | Interrupt FD=%d",
                 i + 1, cpu->nombre_cpu ? cpu->nombre_cpu : "(NULL)",
                 cpu->socket_dispatch, cpu->socket_interrupt);
    }

    log_info(kernel_logger, "------------------------------");
}
void recibir_nombre_interrupt(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con nombre de CPU.");
        return;
    }

    char* nombre_interrupt = extraer_string(buffer);

    // Buscar la CPU correspondiente por socket
    bool fd_correspondiente(void* ptr) {
        t_cpu* cpu = (t_cpu*) ptr;
        return cpu->socket_interrupt == socket;
    }

    t_cpu* cpu_encontrado = list_find(lista_cpu, fd_correspondiente);
    if (cpu_encontrado != NULL) {
        if (cpu_encontrado->nombre_cpu) {
            free(cpu_encontrado->nombre_cpu); // Evitar memory leak
        }
        cpu_encontrado->nombre_cpu = strdup(nombre_interrupt);
    } else {
        log_warning(kernel_logger, "No se encontró una CPU con socket %d", socket);
    }

    free(nombre_interrupt);
    liberar_buffer(buffer);
    mostrar_cpus_registradas();
}

void enviar_interrupcion_a_cpu(int socket, int pid) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(DESALOJAR_PROCESO, buffer);
    enviar_paquete(paquete, socket);
    liberar_paquete(paquete);
}