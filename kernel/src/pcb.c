#include "../includes/pcb.h"
#include <commons/log.h>
#include "../includes/k_global.h"  // Para acceder a kernel_logger


uint64_t get_time_in_milliseconds() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000);
}


// Crear un nuevo PCB
t_pcb* crear_pcb(int pid, int tamanio) {
    t_pcb* pcb = malloc(sizeof(t_pcb));
    pcb->pid = pid;
    pcb->pc = 0;
    pcb->estado_actual = NEW;
    pcb->tamanio = tamanio;
    for (int i = 0; i < 5; i++) {
        pcb->metricas.veces_en_estado[i] = 0;
        pcb->metricas.tiempo_en_estado[i] = 0;
    }
    pcb->nombre_io_en_bloqueo = NULL;
    pcb->tiempo_bloqueo = 0;

    pcb->timestamp_ultimo_cambio = get_time_in_milliseconds(); // o gettimeofday()
    for (int i = 0; i < ESTADO_COUNT; i++) {
    pcb->metricas.tiempo_en_estado[i]= 0;
    pcb->metricas.veces_en_estado[i] = 0;
}
pcb->metricas.veces_en_estado[NEW] = 1; // porque empieza en NEW

    return pcb;
}

// Cambiar el estado de un PCB
void cambiar_estado(t_pcb* pcb, EstadoProceso nuevo_estado) {
    uint64_t ahora = get_time_in_milliseconds();
    uint64_t tiempo_en_estado = ahora - pcb->timestamp_ultimo_cambio;

    // Sumar tiempo al estado anterior
    pcb->metricas.tiempo_en_estado[pcb->estado_actual] += tiempo_en_estado;

    // Cambiar estado
    pcb->estado_actual = nuevo_estado;

    // Incrementar contador del nuevo estado
    pcb->metricas.veces_en_estado[nuevo_estado]++;

    // Actualizar timestamp
    pcb->timestamp_ultimo_cambio = ahora;
}

// Obtener el nombre del estado como string
const char* estado_a_string(EstadoProceso estado) {
    switch (estado) {
        case NEW: return "NEW";
        case READY: return "READY";
        case EXEC: return "EXEC";
        case BLOCKED: return "BLOCKED";
        case EXIT: return "EXIT";
        default: return "DESCONOCIDO";
    }
}


// Loggear el cambio de estado
void loggear_cambio_estado(t_pcb* pcb, EstadoProceso estado_anterior, EstadoProceso estado_nuevo) {
    log_info(kernel_logger, "## PID: %d - Pasa del estado %s al estado %s",
             pcb->pid,
             estado_a_string(estado_anterior),
             estado_a_string(estado_nuevo));
}

void destruir_pcb(t_pcb* pcb) {
    if (pcb == NULL) return;

    if (pcb->nombre_io_en_bloqueo != NULL) {
        free(pcb->nombre_io_en_bloqueo);
    }

    free(pcb);
}
