#ifndef PCB_H_
#define PCB_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>  // Para uint64_t
#include <string.h>
#include <sys/time.h>
#include <commons/log.h>
#include <commons/temporal.h>
#include "../includes/k_global.h"

#include <semaphore.h> // Para semáforos
// Para índices de estados
typedef enum {
    NEW,
    READY,
    EXEC,
    BLOCKED,
    EXIT,
    SUSPENDED_READY,
    SUSPENDED_BLOCKED,
    ESTADO_COUNT
} EstadoProceso;

// Estructura para las métricas
typedef struct {
    int veces_en_estado[ESTADO_COUNT];       // Cantidad de veces en cada estado
    uint64_t tiempo_en_estado[ESTADO_COUNT]; // Tiempo total en cada estado (ms)
} t_metricas;

// Estructura del PCB (Process Control Block)
typedef struct {
    char* nombre_archivo_pseudocodigo;               // Nombre del archivo asociado al proceso
    int pid;
    int pc;
    EstadoProceso estado_actual;             // Usamos enum en lugar de string
    int tamanio;
    t_metricas metricas;
    t_temporal* temporizador_estado; // Para calcular tiempo en estado
    char* nombre_io_en_bloqueo;              // Si está bloqueado por IO
    int tiempo_bloqueo;                      // Tiempo de bloqueo en ms

    bool inicializado_en_memoria;

} t_pcb;


// Funciones para manejar el tiempo
uint64_t get_time_in_milliseconds();
// Funciones para manejar PCBs
t_pcb* crear_pcb(int tamanio, char* nombre_archivo);
void cambiar_estado(t_pcb* pcb, EstadoProceso nuevo_estado);
void loggear_cambio_estado(t_pcb* pcb, EstadoProceso anterior, EstadoProceso nuevo);
void destruir_pcb(t_pcb* pcb);
const char* estado_a_string(EstadoProceso estado);
void encolar_pcb(t_pcb* pcb, EstadoProceso estado);
void desencolar_pcb(t_pcb* pcb, EstadoProceso estado);
void ordenar_cola_segun_plp();
int comparar_pcb_por_tamanio(t_pcb* pcb1, t_pcb* pcb2);
void ordenar_cola_segun_pcp();
void terminar_proceso(t_pcb* pcb);


#endif // PCB_H_
