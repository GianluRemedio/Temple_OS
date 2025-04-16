#ifndef CPU_H_
#define CPU_H_

#include "cpu_global.h"
#include "iniciar_cpu.h"


char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_KERNEL_DISPATCH;
char* PUERTO_KERNEL_INTERRUPT;
char* LOG_LEVEL;

t_log* logger;
t_config* config;

int socket_memoria;
int socket_dispatch;
int socket_interrupt;


#endif