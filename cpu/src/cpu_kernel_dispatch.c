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
			log_error_seguro(cpu_logger, "DESCONEXION KERNEL - DISPATCH");
			salida = 0;
			//exit(EXIT_FAILURE);
			break;
		default:
			log_warning_seguro(cpu_logger,"Operacion desconocida. No quieras meter la pata");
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

    log_info_seguro(cpu_debug_logger, "Nombre del DISPATCH enviado al Kernel: %s", nombre_cpu);
}

void recibir_proceso_de_kernel(int socket) {
    t_buffer* buffer = recibir_buffer(socket);
    if (!buffer) {
        log_error_seguro(cpu_logger, "Error al recibir el proceso.");
        return;
    }

    int pid_recibido = extraer_int(buffer);
    int pc_inicial = extraer_int(buffer);
    log_info_seguro(cpu_logger, "Proceso recibido con PC inicial = %d", pc_inicial);

    pthread_mutex_lock(&mutex_hilo_ejecutar);
    if (hilo_ejecutar_activo) {
        pthread_mutex_unlock(&mutex_hilo_ejecutar); // liberamos para evitar deadlock en join
        pthread_join(hilo_ejecutar_proceso, NULL);  // esperamos a que termine el hilo anterior
        pthread_mutex_lock(&mutex_hilo_ejecutar);   // volvemos a tomar el mutex
        hilo_ejecutar_activo = false;
    }

    int* args = malloc(2 * sizeof(int));
    args[0] = pid_recibido;
    args[1] = pc_inicial;


    pthread_mutex_lock(&mutex_contexto_proceso);
    ejecutando_proceso = true;
    pthread_mutex_unlock(&mutex_contexto_proceso);

    if (pthread_create(&hilo_ejecutar_proceso, NULL, ejecutar_proceso, args) != 0) {
        log_error_seguro(cpu_logger, "Error al crear el hilo de ejecución.");
        free(args);
        pthread_mutex_unlock(&mutex_hilo_ejecutar);
        liberar_buffer(buffer);
        return;
    }

    hilo_ejecutar_activo = true;
    pthread_mutex_unlock(&mutex_hilo_ejecutar);

    liberar_buffer(buffer);
}





void enviar_syscall_de_finalizacion_proceso_a_kernel(int pid) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FINALIZO_PROCESO, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);
    //log_info_seguro(cpu_debug_logger, "Syscall de finalización enviada al Kernel con PC = %d", program_counter);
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

    log_info_seguro(cpu_debug_logger, "Syscall de I/O enviada al Kernel: PID=%d, PC=%d, Dispositivo=%s, Tiempo=%d", pid, pc, dispositivo, tiempo);
}

void enviar_syscall_iniciar_proceso_a_kernel(int pid, char* nombre_archivo, int tamanio) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_string_a_buffer(buffer, nombre_archivo);
    agregar_int_a_buffer(buffer, tamanio);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_INIT_PROC, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);

    log_info_seguro(cpu_debug_logger, "Syscall de inicio de proceso enviada al Kernel: PID=%d, Archivo=%s, Tamaño=%d", pid, nombre_archivo, tamanio);
}

void enviar_syscall_dump_kernel(int pid, int pc){
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, pc);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SYSCALL_DUMP_MEMORY, buffer);
    enviar_paquete(paquete, cl_dispatch_fd);
    liberar_paquete(paquete);

    log_info_seguro(cpu_debug_logger, "Syscall de memory DUMP enviada al Kernel: PID=%d, PC=%d", pid, pc);
}