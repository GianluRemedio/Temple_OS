#ifndef KERNEL_H_
#define KERNEL_H_

#include <utils/utils.h>
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>

t_log* kernel_logger;
t_log* kernel_log_debug;
t_config* kernel_config;

char* IP_MEMORIA;
int PUERTO_MEMORIA;
int PUERTO_ESCUCHA_DISPATCH;
int PUERTO_ESCUCHA_INTERRUPT;
int PUERTO_ESCUCHA_IO;
char* ALGORITMO_PLANIFICACION;
char* ALGORITMO_COLA_NEW;
int ALFA;
int TIEMPO_SUSPENSION;
char* LOG_LEVEL;

#endif