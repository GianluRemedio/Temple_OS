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
//Variables globales
typedef struct {
    int pid;                  // Identificador del proceso
    int tamanio;              // Tamaño total del proceso
    int paginas;              // Cantidad de páginas asignadas
    t_list* tabla_paginas;    // Estructura para administrar sus páginas en memoria
    t_list* niveles_tablas;   // Tablas de páginas multinivel
    int accesos_tablas;
    int instrucciones_solicitadas;
    int swaps_realizados;
    int lecturas_memoria;
    int escrituras_memoria;
    char* nombre_archivo_pseudocodigo; // Nombre del archivo de pseudocódigo
    t_list* instrucciones;    // Lista con todas las instrucciones del proceso
} t_proceso_memoria;


typedef struct {
    
    int numero_pagina;
    bool libre;  // Indica si la página está disponible
} t_pagina;
typedef struct {
    int numero_entrada;
    int referencia;
    bool presente;
} t_entrada_tabla;
typedef struct {
    t_entrada_tabla* entradas;
} t_tabla_paginas;

typedef struct {
    int pid;
    int offset;             // Byte donde empieza en el archivo
    int cantidad_paginas;
} t_swap_index;

typedef struct {
    int pid;                  // Identificador del proceso
    t_list* instrucciones;    // Lista con todas las instrucciones del proceso
} t_archivo_pseudocodigo;

typedef struct {
    char* nombre_cpu;
    int cod_op_inicial;
    int fd_cpu;  // Guardar el File Descriptor correctamente
} t_cpu_conectada;


typedef struct {
    int cod_op;
    int socket_kernel;  // Socket del kernel
    } t_kernel_args;

extern t_log* memoria_logger;
extern t_log* memoria_log_debug;
extern t_config* memoria_config;
extern t_list* lista_procesos_memoria;
extern t_list* lista_cpus;
extern t_pagina* tabla_paginas;
extern t_list* lista_tablas_paginas;
extern t_list* lista_indices_swap;


extern int respuesta;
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
extern void* memoria_usuario;
#endif