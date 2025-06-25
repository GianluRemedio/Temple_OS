#include "../includes/kernel_cpu_dispatch.h"

void* atender_kernel_cpu_dispatch(void* arg){
    int fd_dispatch = *(int*)arg;
    free(arg);
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(fd_dispatch);
		switch (cod_op) {

		case ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL:
		recibir_nombre_dispatch(fd_dispatch);
        break;
        case FINALIZO_PROCESO:
            recibir_syscall_de_finalizar_proceso(fd_dispatch);
            break;
        case SYSCALL_IO:
            recibir_syscall_de_io(fd_dispatch);
            break;
        case SYSCALL_INIT_PROC:
            recibir_syscall_init_proc(fd_dispatch);
            break;
        case SYSCALL_DUMP_MEMORY:
            recibir_syscall_memory_dump(fd_dispatch);
            break;
		case -1:
			log_error(kernel_logger, "DESCONEXION CPU - DISPATCH");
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
        char* ruta_log = string_from_format("./%s.log", cpu_encontrado->nombre_cpu);

        cpu_encontrado->nombre_cpu = strdup(nombre_dispatch);
        cpu_encontrado->logger_cpu = log_create(ruta_log, cpu_encontrado->nombre_cpu, 1, LOG_LEVEL_INFO);
        free(ruta_log);
    }
    log_info(cpu_encontrado->logger_cpu, "Nombre recibido y registrado: %s", cpu_encontrado->nombre_cpu);
    free(nombre_dispatch);
    liberar_buffer(buffer);
}

void enviar_proceso_a_cpu(t_cpu* cpu, t_pcb* pcb) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pcb->pid);
    agregar_int_a_buffer(buffer, pcb->pc);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(EJECUTAR_PROCESO, buffer);
    enviar_paquete(paquete, cpu->socket_dispatch);
    liberar_paquete(paquete);
    }

void recibir_syscall_de_finalizar_proceso(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con syscall de finalizar proceso.");
        return;
    }

    int pid = extraer_int(buffer);
    liberar_buffer(buffer);
    t_pcb* pcb = buscar_pcb_en_todas_las_colas(pid);
    if (pcb == NULL) {
        log_error(kernel_logger, "No se encontró el PCB con PID %d", pid);
        liberar_buffer(buffer);
        return;
    }
    log_info(kernel_logger, "## %d - Solicito syscall - EXIT ", pid);
    terminar_proceso(pcb);
}

void recibir_syscall_de_io(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con syscall de IO.");
        return;
    }
    int pid = extraer_int(buffer);
    int program_counter = extraer_int(buffer);
    int tiempo_bloqueo = extraer_int(buffer);
    char* nombre_io = extraer_string(buffer);
    liberar_buffer(buffer);
    log_info(kernel_logger, "## %d - Solicito syscall - IO ", pid);
    manejar_syscall_io(pid, program_counter,nombre_io, tiempo_bloqueo);
}

void recibir_syscall_init_proc(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con syscall de inicialización de proceso.");
        return;
    }

    int pid = extraer_int(buffer);
    char* nombre_archivo = extraer_string(buffer);
    int tamanio = extraer_int(buffer);
    liberar_buffer(buffer);
    log_info(kernel_logger, "## %d - Solicito syscall - INIT_PROC ", pid);
    crear_pcb(tamanio, nombre_archivo);
}

void recibir_syscall_memory_dump(int socket){
     t_buffer* buffer = recibir_buffer(socket);
    if (buffer == NULL) {
        log_error(kernel_logger, "Error al recibir buffer con syscall de inicialización de proceso.");
        return;
    }

    int pid = extraer_int(buffer);
    int pc= extraer_int(buffer);
    liberar_buffer(buffer);
    t_pcb* pcb= buscar_pcb_en_todas_las_colas(pid);
    if(pcb==NULL){
        log_error(kernel_logger,"Error al buscar pcb para memory dump");
        return;
    }
    pcb->pc=pc+1;
    log_info(kernel_logger, "## %d - Solicito syscall - MEMORY DUMP ", pid);
    bloquear_proceso(pid, DUMP);
    solicitar_dump_a_memoria(pcb);
}