#ifndef KERNEL_H_
#define KERNEL_H_

#include "k_global.h"
#include "iniciar_k.h"

#include "kernel_cpu_dispatch.h"
#include "kernel_cpu_interrupt.h"
#include "kernel_io.h"
#include "kernel_memoria.h"
#include "pcb.h"
#include "kernel_procesos.h"
t_log* kernel_logger;
t_log* kernel_log_debug;
t_config* kernel_config;


//TODO Revisar si estas cosas de variables globales no irian en realidad en un k_blobal.c y que solo queden aca funciones que hagamos en el kernel.c
t_list* lista_io = NULL;
t_list* lista_cpu= NULL;
int pid_counter = 0;


char* IP_MEMORIA;
char* PUERTO_MEMORIA;
char* PUERTO_ESCUCHA_DISPATCH;
char* PUERTO_ESCUCHA_INTERRUPT;
char* PUERTO_ESCUCHA_IO;
char* ALGORITMO_PLANIFICACION;
char* ALGORITMO_COLA_NEW;
char* ALFA;
char* TIEMPO_SUSPENSION;
char* LOG_LEVEL;

int escucha_interrupt_fd;
int escucha_dispatch_fd;
int escucha_io_fd;
int cl_io_fd;
int cl_interrupt_fd;
int cl_dispatch_fd;
int memoria_fd;



#endif