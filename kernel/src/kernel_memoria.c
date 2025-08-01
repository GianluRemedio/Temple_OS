#include "../includes/kernel_memoria.h"


//!! atender_kernel_memoria() ES NECESARIA DEBIDO A QUE LA CONEXION CON MEMORIA ES EFIMERA, LO DEJO POR SI ACASO
// void atender_kernel_memoria(){
// 	bool salida = 1;
// 	while (salida) {
// 		int cod_op = recibir_operacion(memoria_fd);
// 		switch (cod_op) {
// 		case CONFIRMAR_INICIALIZACION:
// 			recibir_confirmacion_inicializacion(memoria_fd);
// 			break;
// 		case -1:
// 			log_error(kernel_logger, "DESCONEXION DE MEMORIA.");
// 			salida = 0;
// 		//  exit(EXIT_FAILURE);
// 			break;
// 		default:
// 			log_warning(kernel_logger,"Operacion desconocida. No quieras meter la pata");
// 			break;
// 		}
// 	}
// }

void pedido_de_inicializacion_de_proceso(t_pcb* pcb, int memoria_fd) {
	t_buffer* buffer = crear_buffer();

	agregar_int_a_buffer(buffer, pcb->pid);
	agregar_int_a_buffer(buffer, pcb->tamanio);
	agregar_string_a_buffer(buffer, pcb->nombre_archivo_pseudocodigo);

	t_paquete* paquete = crear_paquete_con_codigo_de_operacion(INICIALIZAR_PROCESO, buffer);

	enviar_paquete(paquete, memoria_fd);

	liberar_paquete(paquete);
}

void pedido_de_swap_in(t_pcb* pcb, int memoria_fd) {
	t_buffer* buffer = crear_buffer();

	agregar_int_a_buffer(buffer, pcb->pid);

	t_paquete* paquete = crear_paquete_con_codigo_de_operacion(DES_SUSPENDER_PROCESO, buffer);

	enviar_paquete(paquete, memoria_fd);

	liberar_paquete(paquete);
}

void recibir_confirmacion_inicializacion(int socket_memoria, t_pcb* pcb) {

    t_buffer* buffer = recibir_buffer(socket_memoria);
    int confirmacion = extraer_int(buffer);
    int pid = extraer_int(buffer);

    if (pid != pcb->pid) {
        log_error_seguro(kernel_logger, "PID %d - Confirmación de Memoria para PID %d no coincide con el PCB actual.", pid, pcb->pid);
        liberar_buffer(buffer);
        return;
    }
    // t_pcb* pcb = buscar_pcb_en_todas_las_colas(pid); // busca en todas las colas

    if (pcb != NULL) {
        if (pcb->estado_actual != NEW && pcb->estado_actual != SUSPENDED_READY) {
            log_error_seguro(kernel_logger, "PID %d - No se puede confirmar inicialización, el proceso no está en estado NEW o SUSPENDED_READY. Estado actual: %s",  pid, estado_a_string(pcb->estado_actual));
            pcb->inicializado_en_memoria = false;
            liberar_buffer(buffer);
            return;
        }

        pcb->inicializado_en_memoria = (confirmacion == 1);
		if(confirmacion != 1){
            //if(strcmp(ALGORITMO_INGRESO_A_READY, "PMCP")!=0){
            if(true){
            log_debug_seguro(kernel_logger,"no se usa algoritmo PMCP, entonces no se frena por falta de memoria");
                pthread_mutex_lock(&mutex_estado_global);
                //se frena el planificador de largo plazo por el rechazo de memoria hasta que finalice un proceso
                plp_frenado_por_falta_memoria = true;
                pthread_mutex_unlock(&mutex_estado_global);
            }
    	}
        log_info_seguro(kernel_logger, "PID %d - Confirmación de Memoria: %s", pid, confirmacion == 1 ? "OK" : "RECHAZADO");
	}
	else {
        log_error_seguro(kernel_logger, "No se encontró el PCB para PID %d.", pid);

    }

    liberar_buffer(buffer);

}
//!!WARNING: esta funcion no se usa
// void handshake_memoria(){
// 	t_buffer* buffer = crear_buffer();
// 	t_paquete* paquete = crear_paquete_con_codigo_de_operacion(HANDSHAKE_K_M, buffer);
// 	enviar_paquete(paquete, memoria_fd);
// 	liberar_paquete(paquete);
// 	log_info(kernel_logger, "Se envió el handshake a Memoria.");
// }