#include "../includes/cpu_kernel_interrupt.h"

void atender_cpu_kernel_interrupt(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_interrupt_fd);
		switch (cod_op) {
		case DESALOJAR_PROCESO:
			recibir_interrupcion_desalojo(cl_interrupt_fd);
			break;
		case -1:
			log_error_seguro(cpu_logger, "DESCONEXION KERNEL - INTERRUPT.");
			salida = 0;
		//  exit(EXIT_FAILURE);
			break;
		default:
			log_warning_seguro(cpu_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}
void enviar_nombre_a_kernel_interrupt() {
    t_buffer* buffer = crear_buffer();
    agregar_string_a_buffer(buffer, nombre_cpu);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(ENVIAR_NOMBRE_DE_INTERRUPT_A_KERNEL, buffer);
    enviar_paquete(paquete, cl_interrupt_fd);
    liberar_paquete(paquete);

    log_info_seguro(cpu_debug_logger, "Nombre del INTERRUPT enviado al Kernel: %s", nombre_cpu);
}

void recibir_interrupcion_desalojo(int socket) {
    log_info_seguro(cpu_logger, "## Llega interrupción al puerto Interrupt");
    t_buffer* buffer = recibir_buffer(socket);
    int pid = extraer_int(buffer);

    pthread_mutex_lock(&mutex_interrupcion);
    pthread_mutex_lock(&mutex_contexto_proceso);

    if (pid != pid_ejecutando) {
        pthread_mutex_unlock(&mutex_contexto_proceso);
        pthread_mutex_unlock(&mutex_interrupcion);
        log_error_seguro(cpu_logger, "El PID a desalojar no es el que se está ejecutando");
        liberar_buffer(buffer);
        return;
    }

    interrupcion_actual.hay_interrupcion = true;
    interrupcion_actual.socket = socket;
    interrupcion_actual.pid = pid;

    pthread_mutex_unlock(&mutex_contexto_proceso);
    pthread_mutex_unlock(&mutex_interrupcion);
    liberar_buffer(buffer);
}



void enviar_respuesta_interrupcion(int socket, int pid, int pc){
	t_buffer* buffer= crear_buffer();
	agregar_int_a_buffer(buffer,pid);
	agregar_int_a_buffer(buffer,pc);
	t_paquete* paquete = crear_paquete_con_codigo_de_operacion(CONFIRMACION_DESALOJO, buffer);
	enviar_paquete(paquete, socket);
	liberar_paquete(paquete);
}

