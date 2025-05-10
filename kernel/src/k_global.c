#include "../includes/k_global.h"

// Logs y config
t_log* kernel_logger = NULL;
t_log* kernel_log_debug = NULL;
t_config* kernel_config = NULL;

// Configuración
char* IP_MEMORIA = NULL;
char* PUERTO_MEMORIA = NULL;
char* PUERTO_ESCUCHA_DISPATCH = NULL;
char* PUERTO_ESCUCHA_INTERRUPT = NULL;
char* PUERTO_ESCUCHA_IO = NULL;
char* ALGORITMO_PLANIFICACION = NULL;
char* ALGORITMO_COLA_NEW = NULL;
char* ALFA = NULL;
char* ESTIMACION_INICIAL = NULL;
char* TIEMPO_SUSPENSION = NULL;
char* LOG_LEVEL = NULL;

// File descriptors
int escucha_interrupt_fd = 0;
int escucha_dispatch_fd = 0;
int escucha_io_fd = 0;
int cl_io_fd = 0;
int cl_interrupt_fd = 0;
int cl_dispatch_fd = 0;
int memoria_fd = 0;

// Lista de dispositivos IO
t_list* lista_io = NULL;
