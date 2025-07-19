#ifndef MEMORIA_H_
#define MEMORIA_H_

#include "m_global.h"
#include "iniciar_m.h"
#include "memoria_cpu.h"
#include "memoria_kernel.h"
#include "gestionmemoria.h"

// Variables globales
t_log* memoria_logger;
t_log* memoria_log_debug;
t_config* memoria_config;
t_list* lista_procesos_memoria;
t_list* lista_procesos_memoria_suspendidos;
t_list* lista_cpus;
t_pagina* tabla_paginas;
t_list* lista_indices_swap;

int paginas_libres;
char* PUERTO_ESCUCHA;
int TAM_MEMORIA;
int TAM_PAGINA;
int ENTRADAS_POR_TABLA;
int CANTIDAD_NIVELES;
int RETARDO_MEMORIA;
char* PATH_SWAPFILE;
int RETARDO_SWAP;
char* LOG_LEVEL;
char* DUMP_PATH;
char* PATH_INSTRUCCIONES;
int puerto_escucha_fd;
int cl_cpu_fd;
int cl_kernel_fd;
int respuesta;
void* memoria_usuario;
int paginas_totales_en_swap;
pthread_mutex_t mutex_swap_offset;

pthread_mutex_t mutex_tabla_paginas;
pthread_mutex_t mutex_memoria_usuario;
pthread_mutex_t mutex_lista_procesos;
pthread_mutex_t mutex_lista_indices_swap;
pthread_mutex_t mutex_lista_cpus;
pthread_mutex_t mutex_swapfile;

void* gestionar_conexiones(void* _);

#endif
