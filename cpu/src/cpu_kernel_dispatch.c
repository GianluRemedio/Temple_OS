#include "../includes/cpu_kernel_dispatch.h"

void atender_cpu_kernel_dispatch(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(cl_dispatch_fd);
		switch (cod_op) {
            case EJECUTAR_PROCESO:
                recibir_proceso_de_kernel(cl_dispatch_fd);
                break;
            case -1:
			log_error(cpu_logger, "DESCONEXION KERNEL - DISPATCH");
			salida = 0;
			//exit(EXIT_FAILURE);
			break;
		default:
			log_warning(cpu_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}
void enviar_nombre_a_kernel_dispatch() {
    t_buffer* buffer = crear_buffer();
    agregar_string_a_buffer(buffer, nombre_cpu);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);

    log_info(cpu_debug_logger, "Nombre del DISPATCH enviado al Kernel: %s", nombre_cpu);
}

void recibir_proceso_de_kernel(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) {
        log_error(cpu_logger, "Error al recibir el proceso.");
        return;
    }
    //no se como lo llames al pid que te manda kernel, pero el tp dice que te mando pid y pc del proceso :D
    int pid_recibido = extraer_int(buffer);
    int pc_inicial = extraer_int(buffer);
    program_counter = pc_inicial;
    pid_ejecutando = pid_recibido;
    log_info(cpu_logger, "Proceso recibido con PC inicial = %d", program_counter);
    //creo hilo para ejecutar el proceso
    pthread_t hilo_ejecucion_proceso;
    pthread_create(&hilo_ejecucion_proceso,NULL,(void*)ejecutar_proceso,NULL);
    pthread_detach(hilo_ejecucion_proceso);
    ejecutando_proceso = true;

    liberar_buffer(buffer);
}

void enviar_syscall_de_finalizacion_proceso_a_kernel(int pid) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FINALIZO_PROCESO, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);
    //log_info(cpu_debug_logger, "Syscall de finalización enviada al Kernel con PC = %d", program_counter);
}
void enviar_syscall_de_io_a_kernel(int pid, int pc, char* dispositivo, int tiempo) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, pc);
    agregar_int_a_buffer(buffer, tiempo);
    agregar_string_a_buffer(buffer, dispositivo);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_IO, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);

    log_info(cpu_debug_logger, "Syscall de I/O enviada al Kernel: PID=%d, PC=%d, Dispositivo=%s, Tiempo=%d", pid, pc, dispositivo, tiempo);
}

void enviar_syscall_iniciar_proceso_a_kernel(int pid, char* nombre_archivo, int tamanio) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_string_a_buffer(buffer, nombre_archivo);
    agregar_int_a_buffer(buffer, tamanio);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_INIT_PROC, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);

    log_info(cpu_debug_logger, "Syscall de inicio de proceso enviada al Kernel: PID=%d, Archivo=%s, Tamaño=%d", pid, nombre_archivo, tamanio);
}

void enviar_syscall_dump_kernel(int pid_ejecutando, int program_counter){
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid_ejecutando);
    agregar_int_a_buffer(buffer, program_counter);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_DUMP_MEMORY, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);

    log_info(cpu_debug_logger, "Syscall de memory DUMP enviada al Kernel: PID=%d, PC=%d", pid_ejecutando, program_counter);
}