#include "../includes/cpu_memoria.h"

void atender_cpu_memoria(){
	bool salida = 1;
	while (salida) {
		int cod_op = recibir_operacion(socket_memoria_fd);
		switch (cod_op) {
		case FETCH_INSTRUCCION_RESPUESTA:
			char* instruccion = recibir_instruccion();
            free(instruccion);
			break;
		case -1:
			log_error_seguro(cpu_logger, "Desconexion de memoria");
			salida = 0;
		//	exit(EXIT_FAILURE);
			break;
		default:
			log_warning_seguro(cpu_logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
}
void fetch_instruccion(int pid, int pc) {
    //log_info_seguro(cpu_logger, "Solicitando instrucción en PC=%d", pc);

    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, pc);
    log_debug_seguro(cpu_logger,"haciendo fetch. pid enviado:%d, pc:%d", pid, pc);
    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(FETCH_INSTRUCCION, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);
}

char* recibir_instruccion() {
   // log_info_seguro(cpu_logger, "Esperando instrucción desde Memoria...");
    t_buffer* buffer = recibir_buffer(socket_memoria_fd);

    if (!buffer) {
        log_error(cpu_logger, "Error al recibir instrucción de Memoria.");
        return NULL;
    }

    char* instruccion = extraer_string(buffer);
    //log_info_seguro(cpu_logger, "Instrucción recibida: %s", instruccion);
    liberar_buffer(buffer);
    return instruccion; // Retornar la instrucción recibida
}
void enviar_nombre_a_memoria() {
    t_buffer* buffer = crear_buffer();
    agregar_string_a_buffer(buffer, nombre_cpu);

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(HANDSHAKE_C_M, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);
    //log_info_seguro(cpu_logger, "Nombre del CPU enviado a memoria: %s", nombre_cpu);
}

void recibir_variables_para_traduccion_de_direcciones(){
    int cod_op = recibir_operacion(socket_memoria_fd);
    if (cod_op != VARIABLES_PARA_CALCULO_DIRECCIONES) {
            log_error_seguro(cpu_logger, "Error al recibir la instrucción de Memoria. Código de operación: %d", cod_op);
            return;
        }
    t_buffer* buffer = recibir_buffer(socket_memoria_fd);
    if (!buffer) {
        log_error_seguro(cpu_logger, "Error al recibir instrucción de Memoria.");
        return;
    }
    CANTIDAD_NIVELES= extraer_int(buffer);
    ENTRADAS_POR_TABLA= extraer_int(buffer);
    TAM_PAGINA= extraer_int(buffer);
    log_debug_seguro(cpu_logger,"Recibi variables para traduccion de direcciones, niveles=%d, entradas=%d,tam_pagina=%d",CANTIDAD_NIVELES,ENTRADAS_POR_TABLA,TAM_PAGINA);
    liberar_buffer(buffer);
}