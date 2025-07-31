#ifndef M_GLOBAL_H_
#define M_GLOBAL_H_

#include <../../utils/includes/utils.h>
#include <commons/log.h>
#include <stdio.h>
#include <stdlib.h>
#include <commons/config.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <commons/collections/list.h>

// Forward declaration
typedef struct t_tabla_paginas t_tabla_paginas;

typedef struct {
    int numero_entrada;
    bool presente;
    bool es_ultimo_nivel;
    union {
        t_tabla_paginas* siguiente_tabla; // si no es último nivel
        int marco;                        // si es último nivel
    } referencia;
} t_entrada_tabla;

struct t_tabla_paginas {
    t_list* entradas; // Lista de t_entrada_tabla*
};

typedef struct {
    int pid; // Identificador del proceso
    int tamanio; // Tamaño total del proceso
    int paginas; // Cantidad de páginas asignadas
    t_tabla_paginas* tabla_raiz; // Tabla de páginas raíz
    int accesos_tablas;
    int instrucciones_solicitadas;
    int cant_swap_out;
    int cant_swap_in;
    int lecturas_memoria;
    int escrituras_memoria;
    char* nombre_archivo_pseudocodigo;

    t_list* instrucciones;
    int base_para_swap;

} t_proceso_memoria;

typedef struct {
    int numero_pagina;
    bool libre;
} t_pagina;

// typedef struct {
//     int pid;
//     int offset;
//     int cantidad_paginas;
// } t_swap_index;

typedef struct {
    int pid;
    t_list* instrucciones;
} t_archivo_pseudocodigo;

typedef struct {
    char* nombre_cpu;
    int cod_op_inicial;
    int fd_cpu;
} t_cpu_conectada;

typedef struct {
    int cod_op;
    int socket_kernel;
} t_kernel_args;

// Variables globales
extern t_log* memoria_logger;
extern t_log* memoria_log_debug;
extern t_config* memoria_config;
extern t_list* lista_procesos_memoria;
extern t_list* lista_procesos_memoria_suspendidos;
extern t_list* lista_cpus;
extern t_pagina* tabla_paginas;
//extern t_list* lista_indices_swap;

extern int paginas_libres;
extern char* PUERTO_ESCUCHA;
extern int TAM_MEMORIA;
extern int TAM_PAGINA;
extern int ENTRADAS_POR_TABLA;
extern int CANTIDAD_NIVELES;
extern int RETARDO_MEMORIA;
extern char* PATH_SWAPFILE;
extern int RETARDO_SWAP;
extern char* LOG_LEVEL;
extern char* DUMP_PATH;
extern char* PATH_INSTRUCCIONES;
extern int puerto_escucha_fd;
extern int cl_cpu_fd;
extern int cl_kernel_fd;

extern void* memoria_usuario;
extern int paginas_totales_en_swap;
extern pthread_mutex_t mutex_swap_offset;

extern pthread_mutex_t mutex_tabla_paginas;
extern pthread_mutex_t mutex_memoria_usuario;
extern pthread_mutex_t mutex_lista_procesos;
extern pthread_mutex_t mutex_lista_indices_swap;

extern pthread_mutex_t mutex_swapfile;
extern pthread_mutex_t mutex_lista_cpus;

#endif
