#include "../includes/pcb.h"
// Para acceder a kernel_logger


uint64_t get_time_in_milliseconds() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (tv.tv_sec * 1000) + (tv.tv_usec / 1000);
}


// Crear un nuevo PCB
t_pcb* crear_pcb(int tamanio, char* nombre_archivo) {
    if (tamanio <= 0) {
        log_error(kernel_logger, "Error: Tamaño del PCB debe ser mayor que 0");
        return NULL;
    }
    if (nombre_archivo == NULL) {
        log_error(kernel_logger, "Error: Nombre de archivo no puede ser NULL");
        return NULL;
    }
    // Crear el PCB
    t_pcb* pcb = malloc(sizeof(t_pcb));
    if (pcb == NULL) {
        log_error(kernel_logger, "Error: No se pudo asignar memoria para el PCB");
        return NULL;
    }
    // Inicializar el PCB
    pcb->nombre_archivo_pseudocodigo = strdup(nombre_archivo); // Copia segura del string
    pcb->pid = pid_counter;
    pcb->pc = 0;
    pcb->estado_actual = NEW;
    pcb->tamanio = tamanio;
    //? creo que esto esta de mas, porque abajo hace lo mismo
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
    pid_counter++; // Incrementar el PID para el siguiente PCB
    return pcb;
}

// Cambiar el estado de un PCB
void cambiar_estado(t_pcb* pcb, EstadoProceso nuevo_estado) {
    uint64_t ahora = get_time_in_milliseconds();
    uint64_t tiempo_en_estado = ahora - pcb->timestamp_ultimo_cambio;

    // Sumar tiempo al estado anterior
    pcb->metricas.tiempo_en_estado[pcb->estado_actual] += tiempo_en_estado;

    desencolar_pcb(pcb, pcb->estado_actual);
    encolar_pcb(pcb, nuevo_estado);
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
        case SUSPENDED_READY: return "SUSPENDED_READY";
        case SUSPENDED_BLOCKED: return "SUSPENDED_BLOCKED";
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

    if (pcb->nombre_archivo_pseudocodigo != NULL) {
        free(pcb->nombre_archivo_pseudocodigo);
    }
    if (pcb->nombre_io_en_bloqueo != NULL) {
        free(pcb->nombre_io_en_bloqueo);
    }

    free(pcb);
}

// Encolar un PCB en READY
void encolar_pcb(t_pcb* pcb, EstadoProceso estado) {
    switch (estado) {
        case NEW:
            list_add(cola_new, pcb);
            break;
        case READY:
            list_add(cola_ready, pcb);
            break;
        case BLOCKED:
            list_add(cola_blocked, pcb);
            break;
        case EXIT:
            list_add(cola_exit, pcb);
            break;
        case EXEC:
            list_add(cola_exec, pcb);
            break;
        case SUSPENDED_READY:
            list_add(cola_suspended_ready, pcb);
            break;
        case SUSPENDED_BLOCKED:
            list_add(cola_suspended_blocked, pcb);
            break;
        default:
            log_error(kernel_logger, "Estado no válido para encolar PCB");
            return;
    }

}
// Desencolar un PCB
void desencolar_pcb(t_pcb* pcb, EstadoProceso estado) {
    switch (estado) {
        case NEW:
            list_remove_element(cola_new, pcb);
            break;
        case READY:
            list_remove_element(cola_ready, pcb);
            break;
        case BLOCKED:
            list_remove_element(cola_blocked, pcb);
            break;
        case EXIT:
            list_remove_element(cola_exit, pcb);
            break;
        case EXEC:
            list_remove_element(cola_exec, pcb);
            break;
        case SUSPENDED_READY:
            list_remove_element(cola_suspended_ready, pcb);
            break;
        case SUSPENDED_BLOCKED:
            list_remove_element(cola_suspended_blocked, pcb);
            break;
        default:
            log_error(kernel_logger, "Estado no válido para desencolar PCB");
            return;
    }
}
