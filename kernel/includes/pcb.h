#ifndef PCB_H_
#define PCB_H_

#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>  // Para uint64_t
#include <string.h>
#include <sys/time.h>
#include <commons/log.h>
#include "../includes/k_global.h"




// Funciones para manejar el tiempo
uint64_t get_time_in_milliseconds();
// Funciones para manejar PCBs
t_pcb* crear_pcb(int tamanio, char* nombre_archivo);

void loggear_cambio_estado(t_pcb* pcb, EstadoProceso anterior, EstadoProceso nuevo);
void destruir_pcb(t_pcb* pcb);
const char* estado_a_string(EstadoProceso estado);

void ordenar_cola_segun_plp(t_list* cola);
bool comparar_pcb_por_tamanio(void* pcb1, void* pcb2);
bool comparar_pcb_por_rafaga(t_pcb* pcb1, t_pcb* pcb2);
void ordenar_cola_segun_pcp();
void terminar_proceso(t_pcb* pcb);
bool es_transicion_valida(EstadoProceso desde, EstadoProceso hacia);
t_list* obtener_cola_por_estado(EstadoProceso estado);
pthread_mutex_t* obtener_mutex_por_estado(EstadoProceso estado);

bool mover_pcb_seguro(t_pcb* pcb, EstadoProceso origen, EstadoProceso destino);
int obtener_orden_mutex(pthread_mutex_t* mutex);
uint64_t siguiente_rafaga(t_pcb* pcb);



#endif // PCB_H_
