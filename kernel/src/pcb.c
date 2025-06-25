#include "../includes/pcb.h"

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
    pcb->nombre_io_en_bloqueo = NULL;
    pcb->tiempo_bloqueo = 0;

    pcb->temporizador_estado = temporal_create();
    temporal_stop(pcb->temporizador_rafaga = temporal_create());//creo y freno el temporizador de rafaga
    pcb->estimacion_rafaga_anterior=ESTIMACION_INICIAL;
    pcb->tiempo_real_rafaga=0;

    for (int i = 0; i < ESTADO_COUNT; i++) {
    pcb->metricas.tiempo_en_estado[i]= 0;
    pcb->metricas.veces_en_estado[i] = 0;
    }
    pcb->metricas.veces_en_estado[NEW] = 1; // porque empieza en NEW
    pid_counter++; // Incrementar el PID para el siguiente PCB

    pcb->inicializado_en_memoria = false;
    pthread_mutex_lock(&mutex_new);
    encolar_pcb(pcb, NEW); // Encolar el PCB en la cola de NEW
    pthread_mutex_unlock(&mutex_new);
    log_info(kernel_logger,"(%d) Se crea el proceso - Estado: NEW",pcb->pid);
    return pcb;
}

// Cambiar el estado de un PCB
bool cambiar_estado(t_pcb* pcb, EstadoProceso nuevo_estado) {
    log_info(kernel_logger,"## (%d) Pasa del estado %s al estado %s", pcb->pid, estado_a_string(pcb->estado_actual),estado_a_string(nuevo_estado));

    uint64_t tiempo_en_estado = temporal_gettime(pcb->temporizador_estado);

    // Sumar tiempo al estado anterior
    pcb->metricas.tiempo_en_estado[pcb->estado_actual] += tiempo_en_estado;

    if(desencolar_pcb(pcb, pcb->estado_actual)){
        encolar_pcb(pcb, nuevo_estado);}
    else {
        log_error(kernel_log_debug, "Error al desencolar PCB del estado %s", estado_a_string(pcb->estado_actual));
        return false;
    }
    // Cambiar estado
    pcb->estado_actual = nuevo_estado;

    // Incrementar contador del nuevo estado
    pcb->metricas.veces_en_estado[nuevo_estado]++;

    if(nuevo_estado==EXEC){
        pcb->temporizador_rafaga=temporal_create();
    }
    if(nuevo_estado==BLOCKED){
        pcb->tiempo_real_rafaga=temporal_gettime(pcb->temporizador_rafaga);
        pcb->estimacion_rafaga_anterior = ALFA * pcb->tiempo_real_rafaga + (1 - ALFA) * pcb->estimacion_rafaga_anterior;
        pcb->tiempo_real_rafaga = 0;
    }

    // resetear el temporizador
    temporal_destroy(pcb->temporizador_estado);
    pcb->temporizador_estado = temporal_create();
    return true;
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
    if (pcb->temporizador_estado != NULL) {
    temporal_destroy(pcb->temporizador_estado);
    }

    free(pcb);
}

// Encolar un PCB
void encolar_pcb(t_pcb* pcb, EstadoProceso estado) {
    switch (estado) {
        //primer se lockea el mutex de la cola correspondiente
        //despues se agrega el pcb a la cola
        //opcionalmente se ordena la cola segun el algoritmo de planificacion necesario
        //y por ultimo se desbloquea el mutex
        //opcionalmente se hace un sem_post para avisar que hay un nuevo proceso en la cola

        case NEW:
            //pthread_mutex_lock(&mutex_new);
            list_add(cola_new, pcb);
            ordenar_cola_segun_plp(cola_new);
            //pthread_mutex_unlock(&mutex_new);
            sem_post(&sem_procesos_en_new_o_suspended);
            break;

        case READY:
            //pthread_mutex_lock(&mutex_ready);
            list_add(cola_ready, pcb);
            //pthread_mutex_unlock(&mutex_ready);
            sem_post(&sem_procesos_en_ready);
            break;

        case BLOCKED:
            //pthread_mutex_lock(&mutex_blocked);
            list_add(cola_blocked, pcb);
            //pthread_mutex_unlock(&mutex_blocked);
            break;

        case EXEC:
            //pthread_mutex_lock(&mutex_exec);
            list_add(cola_exec, pcb);
            //pthread_mutex_unlock(&mutex_exec);
            break;

        case SUSPENDED_READY:
            //pthread_mutex_lock(&mutex_suspended_ready);
            list_add(cola_suspended_ready, pcb);
            ordenar_cola_segun_plp(cola_suspended_ready);
            //pthread_mutex_unlock(&mutex_suspended_ready);
            sem_post(&sem_procesos_en_new_o_suspended);
            break;

        case SUSPENDED_BLOCKED:
            //pthread_mutex_lock(&mutex_suspended_blocked);
            list_add(cola_suspended_blocked, pcb);
            //pthread_mutex_unlock(&mutex_suspended_blocked);
            break;
        case EXIT:
            return;
        default:
            log_error(kernel_logger, "Estado no válido para encolar PCB");
            return;
    }
}

// Desencolar un PCB
bool desencolar_pcb(t_pcb* pcb, EstadoProceso estado) {
    bool resultado = false;
    switch (estado) {
        //primer se lockea el mutex de la cola correspondiente
        //despues se elimina el pcb de la cola
        //y por ultimo se desbloquea el mutex
        case NEW:
            //pthread_mutex_lock(&mutex_new);
            resultado = list_remove_element(cola_new, pcb);
            //pthread_mutex_unlock(&mutex_new);
            break;

        case READY:
            //pthread_mutex_lock(&mutex_ready);
            resultado = list_remove_element(cola_ready, pcb);
            //pthread_mutex_unlock(&mutex_ready);
            break;

        case BLOCKED:
            //pthread_mutex_lock(&mutex_blocked);
            resultado=list_remove_element(cola_blocked, pcb);
            //pthread_mutex_unlock(&mutex_blocked);
            break;

        case EXEC:
            //pthread_mutex_lock(&mutex_exec);
            resultado=list_remove_element(cola_exec, pcb);
            //pthread_mutex_unlock(&mutex_exec);
            break;

        case SUSPENDED_READY:
            //pthread_mutex_lock(&mutex_suspended_ready);
            resultado=list_remove_element(cola_suspended_ready, pcb);
            //pthread_mutex_unlock(&mutex_suspended_ready);
            break;

        case SUSPENDED_BLOCKED:
            //pthread_mutex_lock(&mutex_suspended_blocked);
            resultado=list_remove_element(cola_suspended_blocked, pcb);
            //pthread_mutex_unlock(&mutex_suspended_blocked);
            break;
        case EXIT:
            return true; // No se desencola de EXIT, solo se destruye
        default:
            log_error(kernel_logger, "Estado no válido para desencolar PCB-estado: %d", estado);
            return false;
    }
    return resultado;
}


void ordenar_cola_segun_plp(t_list* lista) {
    // Implementar la lógica de ordenamiento según el algoritmo de PLP
    // Por ejemplo, si es FIFO, no se necesita hacer nada
    // Si es PMCP, ordenar por tamaño
    //TODO VER TEMA MUTEX DE LAS COLAS
    if (strcmp(ALGORITMO_INGRESO_A_READY, "PMCP") == 0) {
        // PMCP requiere ordenar por tamaño

        list_sort(lista, (void*)comparar_pcb_por_tamanio);

    }
    else if (strcmp(ALGORITMO_INGRESO_A_READY, "FIFO") == 0) {
        // FIFO no necesita ordenamiento
    }
    else {
        log_error(kernel_logger, "Algoritmo de ingreso a READY no soportado: %s", ALGORITMO_INGRESO_A_READY);
    }
}
// Comparar dos PCBs por tamaño
bool comparar_pcb_por_tamanio(t_pcb* pcb1, t_pcb* pcb2) {
    if (!pcb1 || !pcb2) return false;
    return pcb1->tamanio < pcb2->tamanio;
}

bool comparar_pcb_por_rafaga(t_pcb* pcb1, t_pcb* pcb2){
    if (!pcb1 || !pcb2) return false;
    return siguiente_rafaga(pcb1)<siguiente_rafaga(pcb2);
}

uint64_t siguiente_rafaga(t_pcb* pcb) {
    if (pcb->tiempo_real_rafaga == 0)
        return pcb->estimacion_rafaga_anterior;
    return ALFA * pcb->tiempo_real_rafaga + (1 - ALFA) * pcb->estimacion_rafaga_anterior;
}


void ordenar_cola_segun_pcp() {
    // Implementar la lógica de ordenamiento según el algoritmo de PCP
    // Por ejemplo, si es FIFO, no se necesita hacer nada
    // Si es PMCP, ordenar por tamaño
    if (strcmp(ALGORITMO_CORTO_PLAZO, "FIFO") == 0) {
        // FIFO no necesita ordenamiento
    }
    else if (strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0||strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0) {
        list_sort(cola_ready, (void*)comparar_pcb_por_rafaga);
    }
    else {
        log_error(kernel_logger, "Algoritmo de corto plazo no soportado: %s", ALGORITMO_CORTO_PLAZO);
    }
}







t_list* obtener_cola_por_estado(EstadoProceso estado) {
    switch (estado) {
        case NEW: return cola_new;
        case READY: return cola_ready;
        case EXEC: return cola_exec;
        case BLOCKED: return cola_blocked;
        case EXIT: return NULL; // No hay cola para EXIT
        case SUSPENDED_READY: return cola_suspended_ready;
        case SUSPENDED_BLOCKED: return cola_suspended_blocked;
        default:
            log_error(kernel_logger, "Estado no válido para obtener cola");
            return NULL;
    }
}

pthread_mutex_t* obtener_mutex_por_estado(EstadoProceso estado) {
    switch (estado) {
        case NEW: return &mutex_new;
        case READY: return &mutex_ready;
        case EXEC: return &mutex_exec;
        case BLOCKED: return &mutex_blocked;
        case EXIT: return NULL; // No hay mutex para EXIT
        case SUSPENDED_READY: return &mutex_suspended_ready;
        case SUSPENDED_BLOCKED: return &mutex_suspended_blocked;
        default:
            log_error(kernel_logger, "Estado no válido para obtener mutex");
            return NULL;
    }
}