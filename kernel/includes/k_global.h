#ifndef K_GLOBAL_H_
#define K_GLOBAL_H_
// Variables globales.
// -Para evitar errores de variables declaradas doble.
// -Para modularizar el trabajo. Evitar dependencias circulares.
#include <commons/collections/list.h>
#include <../../utils/includes/utils.h>
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/string.h>
#include <commons/config.h>
#include "iniciar_k.h"
#include <semaphore.h>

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

typedef struct {
    int socket;
    char* nombre_io;
    bool bloqueado;
    t_list* lista_procesos_esperando_io;
} t_io;

typedef struct {
    int socket_dispatch;  // Socket para conexión Dispatch
    int socket_interrupt; // Socket para conexión Interrupt
    char* nombre_cpu;     // Identificador de la CPU
    t_log* logger_cpu;
    bool ocupada;         // Indica si la CPU está ocupada
    int pid_en_ejecucion; // PID del proceso en ejecución
} t_cpu;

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

extern bool estado_STOP;
extern bool plp_frenado_por_falta_memoria;

//mutex para estados de procesos para evitar condiciones de carrera en el plp
extern pthread_mutex_t mutex_ready;
extern pthread_mutex_t mutex_new;
extern pthread_mutex_t mutex_suspended_ready;
extern pthread_mutex_t mutex_exec;
extern pthread_mutex_t mutex_blocked;
extern pthread_mutex_t mutex_suspended_blocked;

extern pthread_mutex_t hablar_con_memoria_mutex;

// semaforo para esperar respuesta de interrupcion de cpu
extern sem_t sem_desalojo_completado;


//semaforos para evitar que el plp se ejecute si no hay procesos en ready o new
extern sem_t sem_procesos_en_ready;
extern sem_t sem_procesos_en_new_o_suspended;

//

#endif