#include "../includes/k_global.h"

t_log* kernel_logger = NULL;
t_log* kernel_log_debug = NULL;
t_config* kernel_config = NULL;

t_list* lista_io = NULL;
t_list* lista_cpu = NULL;
t_list* lista_cpu_pendientes = NULL;

int pid_counter = 0;

char* IP_MEMORIA = NULL;
char* PUERTO_MEMORIA = NULL;
char* PUERTO_ESCUCHA_DISPATCH = NULL;
char* PUERTO_ESCUCHA_INTERRUPT = NULL;
char* PUERTO_ESCUCHA_IO = NULL;
char* ALGORITMO_INGRESO_A_READY = NULL;
char* ALGORITMO_CORTO_PLAZO = NULL;
float ALFA = 0;
int TIEMPO_SUSPENSION = 0;
char* LOG_LEVEL = NULL;
int ESTIMACION_INICIAL = 0;

int escucha_interrupt_fd = 0;
int escucha_dispatch_fd = 0;
int escucha_io_fd = 0;
int cl_io_fd = 0;
int cl_interrupt_fd = 0;
int cl_dispatch_fd = 0;

t_list* cola_new = NULL;
t_list* cola_ready = NULL;
t_list* cola_exec = NULL;
t_list* cola_blocked = NULL;
t_list* cola_suspended_ready = NULL;
t_list* cola_suspended_blocked = NULL;
t_list* cola_exit = NULL;
bool estado_STOP = true;
bool plp_frenado_por_falta_memoria = false;

pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_suspended_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exec = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_blocked = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_suspended_blocked = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cpu_pendientes = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_lista_io = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_lista_cpu = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_estado_global = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exit = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_estado_cambiado = PTHREAD_COND_INITIALIZER;

sem_t sem_procesos_en_ready;
sem_t sem_procesos_en_new_o_suspended;
sem_t sem_desalojo_completado;
sem_t sem_cpu_libre;
sem_t sem_espera_srt;

char* nombre_global_temporal;

bool tiene_nombre_cpu_pendiente(void* ptr) {
    t_cpu_pendiente* cpu = (t_cpu_pendiente*) ptr;
    return strcmp(cpu->nombre, nombre_global_temporal) == 0;
}

void emparejar_cpu_por_nombre(char* nombre, int socket, bool es_dispatch) {
    pthread_mutex_lock(&mutex_cpu_pendientes);

    log_debug_seguro(kernel_logger, "Emparejando CPU: %s \n dispatch=%d \n interrupt=%d",
              nombre, es_dispatch ? socket : -1, es_dispatch ? -1 : socket);

    bool tiene_nombre(void* ptr) {
        t_cpu_pendiente* cpu = (t_cpu_pendiente*) ptr;
        return strcmp(cpu->nombre, nombre) == 0;
    }

    t_cpu_pendiente* existente = list_find(lista_cpu_pendientes, tiene_nombre);

    if (existente == NULL) {
        log_debug_seguro(kernel_logger, "Se conectó CPU no existente");
        t_cpu_pendiente* nuevo = malloc(sizeof(t_cpu_pendiente));
        nuevo->nombre = strdup(nombre);
        nuevo->socket_dispatch = es_dispatch ? socket : -1;
        nuevo->socket_interrupt = es_dispatch ? -1 : socket;
        list_add(lista_cpu_pendientes, nuevo);
    } else {
        if (es_dispatch) {
            log_debug_seguro(kernel_logger, "La CPU nueva es dispatch");
            existente->socket_dispatch = socket;
        } else {
            log_debug_seguro(kernel_logger, "La CPU nueva es interrupt");
            existente->socket_interrupt = socket;
        }

        if (existente->socket_dispatch != -1 && existente->socket_interrupt != -1) {
            log_debug_seguro(kernel_logger, "Es una existente completa, se crea CPU definitiva");

            t_cpu* cpu = crear_cpu(existente->socket_dispatch, existente->socket_interrupt);
            cpu->nombre_cpu = strdup(nombre);

            char* ruta_log = string_from_format("./%s.log", nombre);
            cpu->logger_cpu = log_create(ruta_log, nombre, 1, LOG_LEVEL_INFO);
            free(ruta_log);

            pthread_mutex_lock(&mutex_lista_cpu);
            list_add(lista_cpu, cpu);
            pthread_mutex_unlock(&mutex_lista_cpu);

            log_debug_seguro(kernel_logger, "CPU '%s' emparejada correctamente (Dispatch FD=%d, Interrupt FD=%d)",
                     nombre, cpu->socket_dispatch, cpu->socket_interrupt);

            list_remove_element(lista_cpu_pendientes, existente);
            free(existente->nombre);
            free(existente);
        }
    }

    pthread_mutex_unlock(&mutex_cpu_pendientes);
}


t_cpu* crear_cpu(int socket_dispatch, int socket_interrupt) {
    t_cpu* cpu = malloc(sizeof(t_cpu));
    cpu->socket_dispatch = socket_dispatch;
    cpu->socket_interrupt = socket_interrupt;
    cpu->nombre_cpu = NULL;
    cpu->pid_en_ejecucion = -1;
    cpu->ocupada = false;
    sem_post(&sem_cpu_libre);
    return cpu;
}

int obtener_orden_mutex(pthread_mutex_t* mutex) {
    if (mutex == &mutex_estado_global) return ORDEN_MUTEX_ESTADO_GLOBAL;
    if (mutex == &mutex_lista_cpu) return ORDEN_MUTEX_LISTA_CPU;
    if (mutex == &mutex_lista_io) return ORDEN_MUTEX_LISTA_IO;
    if (mutex == &mutex_exec) return ORDEN_MUTEX_EXEC;
    if (mutex == &mutex_ready) return ORDEN_MUTEX_READY;
    if (mutex == &mutex_blocked) return ORDEN_MUTEX_BLOCKED;
    if (mutex == &mutex_suspended_ready) return ORDEN_MUTEX_SUSPENDED_READY;
    if (mutex == &mutex_suspended_blocked) return ORDEN_MUTEX_SUSPENDED_BLOCKED;
    return -1; // Error
}



