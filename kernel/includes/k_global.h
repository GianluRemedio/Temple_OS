#ifndef K_GLOBAL_H_
#define K_GLOBAL_H_

// Variables globales para el módulo Kernel

#include <utils/utils.h>
#include <commons/log.h>
#include <commons/config.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

#include "iniciar_k.h"
#include "kernel_cpu_dispatch.h"
#include "kernel_cpu_interrupt.h"
#include "kernel_io.h"
#include "kernel_memoria.h"

// Loggers
extern t_log* kernel_logger;
extern t_log* kernel_log_debug;

// Config
extern t_config* kernel_config;

// Lista de dispositivos IO
extern t_list* lista_io;

// Estructura para representar un dispositivo IO
typedef struct {
    int socket;
    char* nombre_io;
    bool bloqueado;
    t_list* lista_procesos_esperando_io;
} t_io;

// File descriptors de escucha y conexión
extern int escucha_interrupt_fd;
extern int escucha_dispatch_fd;
extern int escucha_io_fd;

extern int cl_io_fd;
extern int cl_interrupt_fd;
extern int cl_dispatch_fd;
extern int memoria_fd;

// Configuraciones del archivo kernel.config
extern char* IP_MEMORIA;
extern char* PUERTO_MEMORIA;
extern char* PUERTO_ESCUCHA_DISPATCH;
extern char* PUERTO_ESCUCHA_INTERRUPT;
extern char* PUERTO_ESCUCHA_IO;

extern char* ALGORITMO_PLANIFICACION;       // ALGORITMO_CORTO_PLAZO
extern char* ALGORITMO_COLA_NEW;            // ALGORITMO_INGRESO_A_READY

extern char* ALFA;
extern char* ESTIMACION_INICIAL;
extern char* TIEMPO_SUSPENSION;
extern char* LOG_LEVEL;

#endif // K_GLOBAL_H_
