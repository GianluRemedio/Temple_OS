#ifndef CPU_GLOBAL_H_
#define CPU_GLOBAL_H_

#include "iniciar_cpu.h"
#include <../../utils/includes/utils.h>
#include <commons/log.h>

#include <stdio.h>
#include <stdlib.h>
#include <commons/string.h>
#include <commons/config.h>
#include <string.h>
#include <pthread.h>

typedef struct {
    bool hay_interrupcion;
    int socket;
    int pid;
} t_interrupcion;

extern t_interrupcion interrupcion_actual;


extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_KERNEL;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* LOG_LEVEL;


extern int CANTIDAD_NIVELES;
extern int ENTRADAS_POR_TABLA;
extern int TAM_PAGINA;

extern int ENTRADAS_TLB;
extern int ENTRADAS_CACHE;
extern int RETARDO_CACHE;
extern char* REEMPLAZO_CACHE;
extern char* REEMPLAZO_TLB;

extern t_log* cpu_logger;
extern t_log* cpu_debug_logger;
extern t_config* cpu_config;

extern int socket_memoria_fd;
extern int cl_dispatch_fd;
extern int cl_interrupt_fd;

extern char* nombre_cpu;
// extern int program_counter;
//extern int pid_ejecutando;

extern bool ejecutando_proceso;
extern pthread_mutex_t mutex_interrupcion;
extern pthread_mutex_t mutex_hablar_con_memoria;
extern pthread_mutex_t mutex_contexto_proceso;

extern pthread_t hilo_ejecutar_proceso;
extern bool hilo_ejecutar_activo;
extern pthread_mutex_t mutex_hilo_ejecutar;


extern t_list* tlb;
extern t_list* cache;
#endif
