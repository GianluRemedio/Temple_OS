#ifndef CPU_GLOBAL_H_
#define CPU_GLOBAL_H_

#include "iniciar_cpu.h"
#include <utils/utils.h>
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>

extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* IP_KERNEL;
extern char* PUERTO_KERNEL_DISPATCH;
extern char* PUERTO_KERNEL_INTERRUPT;
extern char* LOG_LEVEL;

extern t_log* logger;
extern t_config* config;

extern int socket_memoria;
extern int socket_dispatch;
extern int socket_interrupt;

#endif