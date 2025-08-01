#ifndef CPU_H_
#define CPU_H_

#include "cpu_global.h"
#include "iniciar_cpu.h"
#include "cpu_kernel_dispatch.h"
#include "cpu_kernel_interrupt.h"
#include "cpu_memoria.h"
#include "ejecutar_proceso.h"
#include "mmu.h"

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_ESCUCHA_DISPATCH;
char* PUERTO_ESCUCHA_INTERRUPT;
char* LOG_LEVEL;

int CANTIDAD_NIVELES=-1;
int ENTRADAS_POR_TABLA=-1;
int TAM_PAGINA=-1;

int ENTRADAS_TLB=-1;
int ENTRADAS_CACHE=-1;
int RETARDO_CACHE=-1;
char* REEMPLAZO_CACHE;
char* REEMPLAZO_TLB;

t_list* tlb;
t_list* cache;
t_log* cpu_logger;
t_log* cpu_debug_logger;
t_config* cpu_config;

int socket_memoria_fd;
int cl_dispatch_fd;
int cl_interrupt_fd;

char* nombre_cpu;

pthread_mutex_t mutex_hablar_con_memoria;
pthread_mutex_t mutex_contexto_proceso;
t_interrupcion interrupcion_actual;

pthread_t hilo_ejecutar_proceso;
bool hilo_ejecutar_activo = false;
pthread_mutex_t mutex_hilo_ejecutar;

void liberar_recursos();

#endif