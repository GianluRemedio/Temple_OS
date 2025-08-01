#ifndef K_GLOBAL_H_
#define K_GLOBAL_H_

#include <commons/collections/list.h>
#include <../../utils/includes/utils.h>
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/string.h>
#include <commons/config.h>
#include "iniciar_k.h"
#include <semaphore.h>

#include <commons/temporal.h>
// Para índices de estados

//? no se si es necesario incluir esto
//#include "kernel_cpu_dispatch.h"
//#include "kernel_cpu_interrupt.h"
//#include "kernel_io.h"
//#include "kernel_memoria.h"
#include <pthread.h>
#include <errno.h>
extern t_log* kernel_logger;
extern t_log* kernel_log_debug;
extern t_config* kernel_config;

extern t_list* lista_io;
extern t_list* lista_cpu;
// Estructura para las métricas
typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    EXIT,
    SUSPENDED_READY,
    SUSPENDED_BLOCKED,
    ESTADO_COUNT
} EstadoProceso;

typedef struct {
    int veces_en_estado[ESTADO_COUNT];       // Cantidad de veces en cada estado
    uint64_t tiempo_en_estado[ESTADO_COUNT]; // Tiempo total en cada estado (ms)
} t_metricas;

// Estructura del PCB (Process Control Block)
typedef struct {
    char* nombre_archivo_pseudocodigo;               // Nombre del archivo asociado al proceso
    int pid;
    int pc;
    EstadoProceso estado_actual;             // Usamos enum en lugar de string
    int tamanio;
    t_metricas metricas;
    t_temporal* temporizador_estado; // Para calcular tiempo en estado
    int tiempo_bloqueo;                      // Tiempo de bloqueo en ms
    uint64_t tiempo_real_rafaga;
    uint64_t estimacion_rafaga_anterior;
    t_temporal* temporizador_rafaga;

    bool inicializado_en_memoria;
    bool en_syscall_bloqueante;
    bool esperando_respuesta_desalojo;
    bool en_suspension;
    bool fue_desalojado;
    pthread_mutex_t mutex_pcb;
    pthread_cond_t cond_estado;


} t_pcb;
typedef enum {
    ORDEN_MUTEX_ESTADO_GLOBAL = 0,
    ORDEN_MUTEX_LISTA_CPU,
    ORDEN_MUTEX_LISTA_IO,
    ORDEN_MUTEX_EXEC,
    ORDEN_MUTEX_READY,
    ORDEN_MUTEX_BLOCKED,
    ORDEN_MUTEX_SUSPENDED_READY,
    ORDEN_MUTEX_SUSPENDED_BLOCKED,
    ORDEN_MUTEX_COUNT
} OrdenMutex;


// Orden total de estados para evitar deadlocks
typedef enum {
    ESTADO_NEW = 0,
    ESTADO_SUSP_READY,
    ESTADO_READY,
    ESTADO_EXEC,
    ESTADO_BLOCKED,
    ESTADO_SUSP_BLOCKED,
    ESTADO_EXIT
} orden_estado_t;

typedef struct {
    char* nombre_io;
    t_list* lista_procesos_esperando_io;
    t_list* lista_instancias_io;
    pthread_mutex_t mutex_io;
} t_io;

typedef struct {
    int socket;
    bool bloqueado;
    t_pcb* proceso_bloqueado;
} t_instancia_io;



typedef struct {
    int socket_dispatch;  // Socket para conexión Dispatch
    int socket_interrupt; // Socket para conexión Interrupt
    char* nombre_cpu;     // Identificador de la CPU
    t_log* logger_cpu;
    bool ocupada;         // Indica si la CPU está ocupada
    int pid_en_ejecucion; // PID del proceso en ejecución
} t_cpu;

typedef struct {
    char* nombre;
    int socket_dispatch;
    int socket_interrupt;
} t_cpu_pendiente;

extern t_list* lista_cpu_pendientes;
extern pthread_mutex_t mutex_cpu_pendientes;


extern int escucha_interrupt_fd;
extern int escucha_dispatch_fd;
extern int escucha_io_fd;
extern int cl_io_fd;
extern int cl_interrupt_fd;
extern int cl_dispatch_fd;


extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* PUERTO_ESCUCHA_IO;
extern char* ALGORITMO_INGRESO_A_READY;
extern char* ALGORITMO_CORTO_PLAZO;
extern float ALFA;
extern int TIEMPO_SUSPENSION;
extern char* LOG_LEVEL;
extern int ESTIMACION_INICIAL;
extern int pid_counter;


extern t_list* cola_new;
extern t_list* cola_ready;
extern t_list* cola_exec;
extern t_list* cola_blocked;
extern t_list* cola_suspended_ready;
extern t_list* cola_suspended_blocked;
extern t_list* cola_exit;
extern bool estado_STOP;
extern bool plp_frenado_por_falta_memoria;

//mutex para estados de procesos para evitar condiciones de carrera en el plp
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_new;
extern pthread_mutex_t mutex_suspended_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_blocked;
extern pthread_mutex_t mutex_suspended_blocked;
extern pthread_mutex_t mutex_exit;

extern pthread_mutex_t mutex_lista_io;
extern pthread_mutex_t mutex_estado_global;
extern pthread_cond_t cond_estado_cambiado;
extern pthread_mutex_t mutex_lista_cpu;

// semaforo para esperar respuesta de interrupcion de cpu
extern sem_t sem_desalojo_completado;


//semaforos para evitar que el plp se ejecute si no hay procesos en ready o new
extern sem_t sem_procesos_en_ready;
extern sem_t sem_procesos_en_new_o_suspended;
extern sem_t sem_cpu_libre;
extern sem_t sem_espera_srt;

//




void emparejar_cpu_por_nombre(char* nombre, int socket, bool es_dispatch);
t_cpu* crear_cpu(int socket_dispatch, int socket_interrupt);
#endif