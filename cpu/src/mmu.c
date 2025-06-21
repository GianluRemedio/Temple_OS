#include "../includes/mmu.h"

// Función auxiliar para calcular potencias enteras
int potencia_entera(int base, int exponente) {
    int resultado = 1;
    for (int i = 0; i < exponente; ++i) {
        resultado *= base;
    }
    return resultado;
}

int* obtener_entradas_niveles(int direccion_logica, int cantidad_niveles, int entradas_por_tabla, int* desplazamiento_out) {
    int nro_pagina = direccion_logica / TAM_PAGINA;
    *desplazamiento_out = direccion_logica % TAM_PAGINA;

    int* entradas = malloc(sizeof(int) * cantidad_niveles);
    if (entradas == NULL) {
        return NULL; // Manejo de error por falta de memoria
    }

    for (int nivel = 0; nivel < cantidad_niveles; nivel++) {
        int exponente = cantidad_niveles - 1 - nivel;
        int potencia = potencia_entera(entradas_por_tabla, exponente);
        entradas[nivel] = (nro_pagina / potencia) % entradas_por_tabla;
    }

    return entradas;
}

int solicitar_marco_a_memoria(int pid, int* entradas, int niveles) {
    t_buffer* buffer = crear_buffer();
    agregar_int_a_buffer(buffer, pid);
    agregar_int_a_buffer(buffer, niveles);
    for (int i = 0; i < niveles; i++) {
        agregar_int_a_buffer(buffer, entradas[i]);
    }

    t_paquete* paquete = crear_paquete_con_codigo_de_operacion(SOLICITAR_MARCO, buffer);
    enviar_paquete(paquete, socket_memoria_fd);
    liberar_paquete(paquete);

    int cod_op = recibir_operacion(socket_memoria_fd);
    if (cod_op != RESPUESTA_MARCO) return -1;

    t_buffer* respuesta = recibir_buffer(socket_memoria_fd);
    int marco = extraer_int(respuesta);
    liberar_buffer(respuesta);
    log_debug(cpu_logger,"numero de marco = %d", marco);
    return marco;
}

int traducir_direccion_logica(int direccion_logica, int pid) {
    int desplazamiento;
    int* entradas = obtener_entradas_niveles(direccion_logica, CANTIDAD_NIVELES, ENTRADAS_POR_TABLA, &desplazamiento);

    int marco = solicitar_marco_a_memoria(pid, entradas, CANTIDAD_NIVELES);

    free(entradas);

    if (marco == -1) {
        log_error(cpu_logger, "Error al obtener marco para PID %d", pid);
        return -1;
    }

    return marco * TAM_PAGINA + desplazamiento;
}
