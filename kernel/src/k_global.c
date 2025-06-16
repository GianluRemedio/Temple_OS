#include "../includes/k_global.h"

t_log* kernel_logger = NULL;
t_log* kernel_log_debug = NULL;
t_config* kernel_config = NULL;

t_list* lista_io = NULL;
t_list* lista_cpu = NULL;

int pid_counter = 0;

char* IP_MEMORIA = NULL;
char* PUERTO_MEMORIA = NULL;
char* PUERTO_ESCUCHA_DISPATCH = NULL;
char* PUERTO_ESCUCHA_INTERRUPT = NULL;
char* PUERTO_ESCUCHA_IO = NULL;
char* ALGORITMO_INGRESO_A_READY = NULL;
char* ALGORITMO_CORTO_PLAZO = NULL;
float ALFA = 0;
int TIEMPO_SUSPENSION = 0;
char* LOG_LEVEL = NULL;
int ESTIMACION_INICIAL = 0;


int escucha_interrupt_fd = 0;
int escucha_dispatch_fd = 0;
int escucha_io_fd = 0;
int cl_io_fd = 0;
int cl_interrupt_fd = 0;
int cl_dispatch_fd = 0;


t_list* cola_new = NULL;
t_list* cola_ready = NULL;
t_list* cola_exec = NULL;
t_list* cola_blocked = NULL;
t_list* cola_suspended_ready = NULL;
t_list* cola_suspended_blocked = NULL;

bool estado_STOP = true;
bool plp_frenado_por_falta_memoria = false;

pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_new = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_suspended_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exec = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_blocked = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_suspended_blocked = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t hablar_con_memoria_mutex = PTHREAD_MUTEX_INITIALIZER;

sem_t sem_procesos_en_ready;
sem_t sem_procesos_en_new_o_suspended;

sem_t sem_desalojo_completado;



