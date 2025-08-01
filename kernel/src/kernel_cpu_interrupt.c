#include "../includes/kernel_cpu_interrupt.h"
#include "../includes/planificadores.h"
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
			log_error_seguro(kernel_logger, "DESCONEXION CPU - INTERRUPT.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning_seguro(kernel_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}

return NULL;
}
/*

void mostrar_cpus_registradas() {
    log_info_seguro(kernel_logger, "------ CPUs Registradas ------");

    for (int i = 0; i < list_size(lista_cpu); i++) {
        t_cpu* cpu = list_get(lista_cpu, i);
        log_info_seguro(kernel_logger, "CPU %d: Nombre=%s | Dispatch FD=%d | Interrupt FD=%d",
                 i + 1, cpu->nombre_cpu ? cpu->nombre_cpu : "(NULL)",
                 cpu->socket_dispatch, cpu->socket_interrupt);
    }

    log_info_seguro(kernel_logger, "------------------------------");
}
*/
void recibir_nombre_interrupt(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) return;
    //mostrar_cpus_registradas();
    char* nombre = extraer_string(buffer);
    log_debug_seguro(kernel_logger,"recibi nombre de un interrupt");
    emparejar_cpu_por_nombre(nombre, socket, false);

    free(nombre);
    liberar_buffer(buffer);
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

    pthread_mutex_lock(&mutex_ready);
    pthread_mutex_lock(&mutex_exec);

    t_pcb* pcb = buscar_pcb_en_cola(cola_exec, pid);
    if (pcb == NULL) {
        pthread_mutex_unlock(&mutex_exec);
        pthread_mutex_unlock(&mutex_ready);
        log_info_seguro(kernel_logger, "PCB no encontrado en EXEC para actualizar PC por desalojo, es posible que ya pasara a BLOCKED");
        sem_post(&sem_desalojo_completado);  // Evita bloqueo del planificador
        liberar_buffer(buffer);
        return;
    }

    pthread_mutex_lock(&pcb->mutex_pcb);
    bool en_syscall = pcb->en_syscall_bloqueante;

    if (en_syscall) {
        pthread_mutex_unlock(&pcb->mutex_pcb);
        log_debug_seguro(kernel_logger, "PID %d está en syscall bloqueante, no se mueve a READY", pid);
        pthread_mutex_unlock(&mutex_exec);
        pthread_mutex_unlock(&mutex_ready);
        sem_post(&sem_desalojo_completado);
        liberar_buffer(buffer);
        return;
    }
    pcb->esperando_respuesta_desalojo=false;
    pcb->pc = pc;
    pthread_mutex_unlock(&pcb->mutex_pcb);
    log_debug_seguro(kernel_logger, "PID %d tiempo restante:%d", pcb->pid, tiempo_restante(pcb));
    mover_pcb_seguro(pcb, pcb->estado_actual, READY);

    pthread_mutex_unlock(&mutex_exec);
    pthread_mutex_unlock(&mutex_ready);

    pthread_mutex_lock(&mutex_lista_cpu);
    t_cpu* cpu = buscar_cpu_por_pid(pid);
    if (cpu) {
        cpu->ocupada = false;
        cpu->pid_en_ejecucion = -1;
        sem_post(&sem_cpu_libre);
    } else {
        log_error_seguro(kernel_logger, "CPU no encontrada para liberar por desalojo");
    }
    pthread_mutex_unlock(&mutex_lista_cpu);

    sem_post(&sem_desalojo_completado);
    liberar_buffer(buffer);
}
