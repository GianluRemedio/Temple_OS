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
        case CONFIRMACION_DESALOJO:
            recibir_respuesta_de_interrupcion(fd_interrupt);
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

void recibir_respuesta_de_interrupcion(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    int pid = extraer_int(buffer);
    int pc = extraer_int(buffer);

    pthread_mutex_lock(&mutex_exec);
    t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
    if (pcb == NULL) {
        log_error(kernel_logger, "PCB no encontrado en EXEC para actualizar PC por desalojo");
        pthread_mutex_unlock(&mutex_exec);
        liberar_buffer(buffer);
        return;
    }

    pcb->pc = pc;

    // Cambiar estado de EXEC a READY (requiere ambos mutexes)
    pthread_mutex_lock(&mutex_ready);
    cambiar_estado(pcb, READY);
    pthread_mutex_unlock(&mutex_ready);
    pthread_mutex_unlock(&mutex_exec);

    sem_post(&sem_procesos_en_ready);

    // Liberar CPU
    t_cpu* cpu = buscar_cpu_por_pid(pid);
    if (cpu == NULL) {
        log_error(kernel_logger, "CPU no encontrada para liberar por desalojo");
    } else {
        cpu->ocupada = false;
        cpu->pid_en_ejecucion = -1;
    }

    sem_post(&sem_desalojo_completado);
    liberar_buffer(buffer);
}

