#ifndef CPU_H_
#define CPU_H_

#include "cpu_global.h"
#include "iniciar_cpu.h"

void iniciar_loggers();  
void iniciar_config(); 

char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* IP_KERNEL;
char* PUERTO_ESCUCHA_DISPATCH;
char* PUERTO_ESCUCHA_INTERRUPT;
char* LOG_LEVEL;

t_log* cpu_logger;
t_log* cpu_debug_logger;
t_config* cpu_config;

int socket_memoria;
int socket_dispatch;
int socket_interrupt;


#endif