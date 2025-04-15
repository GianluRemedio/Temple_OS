#ifndef K_GESTOR_H_
#define K_GESTOR_H_
// Variables globales.
// -Para evitar errores de variables declaradas doble.
// -Para modularizar el trabajo. Evitar dependencias circulares.

#include <utils/utils.h>
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include "iniciar_k.h" 

extern t_log* kernel_logger;
extern t_log* kernel_log_debug;
extern t_config* kernel_config;

extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* PUERTO_ESCUCHA_IO;
extern char* ALGORITMO_PLANIFICACION;
extern char* ALGORITMO_COLA_NEW;
extern char* ALFA;
extern char* TIEMPO_SUSPENSION;
extern char* LOG_LEVEL;

#endif 