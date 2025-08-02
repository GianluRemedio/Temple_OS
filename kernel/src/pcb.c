#include "../includes/pcb.h"


// Obtener mutex por estado
pthread_mutex_t* obtener_mutex_por_estado(EstadoProceso estado) {
    switch (estado) {
        case NEW: return &mutex_new;
        case READY: return &mutex_ready;
        case EXEC: return &mutex_exec;
        case BLOCKED: return &mutex_blocked;
        case SUSPENDED_READY: return &mutex_suspended_ready;
        case SUSPENDED_BLOCKED: return &mutex_suspended_blocked;
        case EXIT: return &mutex_exit;
        default: return NULL;
    }
}

// Obtener cola por estado
t_list* obtener_cola_por_estado(EstadoProceso estado) {
    switch (estado) {
        case NEW: return cola_new;
        case READY: return cola_ready;
        case EXEC: return cola_exec;
        case BLOCKED: return cola_blocked;
        case SUSPENDED_READY: return cola_suspended_ready;
        case SUSPENDED_BLOCKED: return cola_suspended_blocked;
        case EXIT: return cola_exit;
        default: return NULL;
    }
}

// Validar transiciones permitidas
bool es_transicion_valida(EstadoProceso origen, EstadoProceso destino) {
    if (origen == destino) return false;
    return true;
}

// Comparador de orden de estados
int orden_estado(EstadoProceso estado) {
    switch (estado) {
        case NEW: return ESTADO_NEW;
        case SUSPENDED_READY: return ESTADO_SUSP_READY;
        case READY: return ESTADO_READY;
        case EXEC: return ESTADO_EXEC;
        case BLOCKED: return ESTADO_BLOCKED;
        case SUSPENDED_BLOCKED: return ESTADO_SUSP_BLOCKED;
        case EXIT: return ESTADO_EXIT;
        default: return -1;
    }
}

bool mover_pcb_seguro(t_pcb* pcb, EstadoProceso origen, EstadoProceso destino) {
    if (!es_transicion_valida(origen, destino)) return false;

    t_list* cola_origen = obtener_cola_por_estado(origen);
    t_list* cola_destino = obtener_cola_por_estado(destino);

    pthread_mutex_lock(&pcb->mutex_pcb);
    if (pcb->estado_actual != origen) {
        pthread_mutex_unlock(&pcb->mutex_pcb);
        log_warning_seguro(kernel_logger,"estado actual del pcb no coincide con supuesto origen del cual se quiere mover. ESTADO REAL: %s, SUPUESTO ORIGEN:%s, DESTINO:%s", estado_a_string(pcb->estado_actual),estado_a_string(origen), estado_a_string(destino));
        return false;
    }

    if (origen == EXEC) {
        temporal_stop(pcb->temporizador_rafaga);
        pcb->tiempo_real_rafaga = temporal_gettime(pcb->temporizador_rafaga);
        //log_debug_seguro(kernel_logger,"tiempo_real_rafaga de pid%d :%d", pcb->pid,pcb->tiempo_real_rafaga);

        if (destino != READY) {
            pcb->fue_desalojado = false;
            pcb->estimacion_rafaga_anterior = siguiente_rafaga(pcb);
        }
        else{
            pcb->fue_desalojado=true;
        }
    }



    list_remove_element(cola_origen, pcb);
    list_add(cola_destino, pcb);

    uint64_t tiempo_en_estado = temporal_gettime(pcb->temporizador_estado);
    pcb->metricas.tiempo_en_estado[origen] += tiempo_en_estado;
    pcb->metricas.veces_en_estado[destino]++;
    pcb->estado_actual = destino;

    temporal_destroy(pcb->temporizador_estado);
    pcb->temporizador_estado = temporal_create();

    // Reinicio del temporizador de ráfaga al entrar a EXEC
    if (destino == EXEC) {
        pcb->tiempo_real_rafaga = 0;
        temporal_destroy(pcb->temporizador_rafaga);
        pcb->temporizador_rafaga = temporal_create();
    }



    if (pcb->estado_actual == BLOCKED && pcb->en_suspension) {
    pthread_cond_broadcast(&pcb->cond_estado);
    }

    pthread_mutex_unlock(&pcb->mutex_pcb);

    if (destino == READY)
       { ordenar_cola_segun_pcp();

        if(strcmp(ALGORITMO_CORTO_PLAZO,"SRT")==0) sem_post(&sem_espera_srt);
        sem_post(&sem_procesos_en_ready);

    }
    if(strcmp(ALGORITMO_CORTO_PLAZO,"SRT")==0 && origen==EXEC && (destino==EXIT || destino==BLOCKED)){
        sem_post(&sem_espera_srt);
    }
    if (destino == NEW){
        ordenar_cola_segun_plp(cola_new);
        sem_post(&sem_procesos_en_new_o_suspended);}
        if(strcmp(ALGORITMO_INGRESO_A_READY,"PMCP")==0){
        pthread_mutex_lock(&mutex_estado_global);
        plp_frenado_por_falta_memoria = false;
        pthread_cond_signal(&cond_estado_cambiado);
        pthread_mutex_unlock(&mutex_estado_global);
    }
    if ( destino == SUSPENDED_READY){
        ordenar_cola_segun_plp(cola_suspended_ready);
        sem_post(&sem_procesos_en_new_o_suspended);
        if(strcmp(ALGORITMO_INGRESO_A_READY,"PMCP")==0){
        pthread_mutex_lock(&mutex_estado_global);
        plp_frenado_por_falta_memoria = false;
        pthread_cond_signal(&cond_estado_cambiado);
        pthread_mutex_unlock(&mutex_estado_global);
    }
    }

    log_info_seguro(kernel_logger, "## (%d) Pasa del estado %s al estado %s",
                    pcb->pid, estado_a_string(origen), estado_a_string(destino));


    return true;
}


t_pcb* crear_pcb(int tamanio, char* nombre_archivo) {
    if (tamanio < 0) {
        log_error_seguro(kernel_logger, "Error: Tamaño del PCB debe ser mayor que 0");
        return NULL;
    }
    if (nombre_archivo == NULL) {
        log_error_seguro(kernel_logger, "Error: Nombre de archivo no puede ser NULL");
        return NULL;
    }

    t_pcb* pcb = malloc(sizeof(t_pcb));
    if (pcb == NULL) {
        log_error_seguro(kernel_logger, "Error: No se pudo asignar memoria para el PCB");
        return NULL;
    }

    pcb->nombre_archivo_pseudocodigo = strdup(nombre_archivo);
    pcb->pid = pid_counter++;
    pcb->pc = 0;
    pcb->estado_actual = NEW;
    pcb->tamanio = tamanio;

    pcb->tiempo_bloqueo = 0;
    pcb->temporizador_estado = temporal_create();
    temporal_stop(pcb->temporizador_rafaga = temporal_create());
    pcb->estimacion_rafaga_anterior = ESTIMACION_INICIAL;
    pcb->tiempo_real_rafaga = 0;
    pcb->inicializado_en_memoria = false;
    pcb->en_suspension = false;
    pcb->en_syscall_bloqueante=false;
    pcb->fue_desalojado=false;
    for (int i = 0; i < ESTADO_COUNT; i++) {
        pcb->metricas.tiempo_en_estado[i] = 0;
        pcb->metricas.veces_en_estado[i] = 0;
    }
    pcb->metricas.veces_en_estado[NEW] = 1;
    pcb->esperando_respuesta_desalojo=false;
    pthread_mutex_init(&pcb->mutex_pcb, NULL);

    // Encolar manualmente en NEW
    pthread_mutex_lock(&mutex_new);
    list_add(cola_new, pcb);
    ordenar_cola_segun_plp(cola_new);
    pthread_mutex_unlock(&mutex_new);

    pthread_cond_init(&pcb->cond_estado, NULL);

    sem_post(&sem_procesos_en_new_o_suspended);
    log_info_seguro(kernel_logger, "(%d) Se crea el proceso - Estado: NEW", pcb->pid);
    return pcb;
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
    log_info_seguro(kernel_logger, "## PID: %d - Pasa del estado %s al estado %s",
             pcb->pid,
             estado_a_string(estado_anterior),
             estado_a_string(estado_nuevo));
}



void destruir_pcb(t_pcb* pcb) {
    if (!pcb) return;

    // Liberar nombre del archivo
    if (pcb->nombre_archivo_pseudocodigo) {
        free(pcb->nombre_archivo_pseudocodigo);
        pcb->nombre_archivo_pseudocodigo = NULL;
    }

    // Liberar temporizadores
    if (pcb->temporizador_estado) {
        temporal_destroy(pcb->temporizador_estado);
        pcb->temporizador_estado = NULL;
    }

    if (pcb->temporizador_rafaga) {
        temporal_destroy(pcb->temporizador_rafaga);
        pcb->temporizador_rafaga = NULL;
    }

    // Destruir sincronización si fue inicializada
    pthread_mutex_destroy(&pcb->mutex_pcb);
    pthread_cond_destroy(&pcb->cond_estado);

    // Liberar estructura principal
    free(pcb);
}



void ordenar_cola_segun_plp(t_list* lista) {
    if (strcmp(ALGORITMO_INGRESO_A_READY, "PMCP") == 0) {
        list_sort(lista, comparar_pcb_por_tamanio);
    }
    log_debug_seguro(kernel_logger, "ordene la cola");
    // FIFO no requiere ordenamiento
}

void ordenar_cola_segun_pcp() {
    if (strcmp(ALGORITMO_CORTO_PLAZO, "SJF") == 0 || strcmp(ALGORITMO_CORTO_PLAZO, "SRT") == 0) {
        list_sort(cola_ready, comparar_pcb_por_rafaga);
    }
    // FIFO no requiere ordenamiento
}
uint64_t siguiente_rafaga(t_pcb* pcb) {
    if (pcb->fue_desalojado){
        return pcb->estimacion_rafaga_anterior - pcb->tiempo_real_rafaga;
    }
    else if (pcb->tiempo_real_rafaga <= 0)
        return pcb->estimacion_rafaga_anterior;

    else return ALFA * pcb->tiempo_real_rafaga + (1 - ALFA) * pcb->estimacion_rafaga_anterior;
}
bool comparar_pcb_por_tamanio(void* a, void* b) {
	t_pcb* pcb1 = (t_pcb*) a;
	t_pcb* pcb2 = (t_pcb*) b;
    return pcb1->tamanio <= pcb2->tamanio;
}

bool comparar_pcb_por_rafaga(void* a, void* b) {
    t_pcb* pcb1 = (t_pcb*) a;
	t_pcb* pcb2 = (t_pcb*) b;
    return siguiente_rafaga(pcb1) <= siguiente_rafaga(pcb2);
}
