#ifndef PLANIFICACION_H
#define PLANIFICACION_H

#include "kernel.h"
#include "k_global.h"
#include "pcb.h"
#include "kernel_procesos.h"
#include "kernel_cpu_dispatch.h"
#include "kernel_cpu_interrupt.h"
#include <time.h>

// Hilos de planificación
void* planificador_largo_plazo(void* _);
void* planificador_corto_plazo(void* _);

// Funciones auxiliares
bool solicitar_inicio_proceso(t_pcb* pcb);
t_cpu* obtener_cpu_libre();
void* proceso_con_mayor_tiempo_restante(void* elem1, void* elem2);
uint64_t tiempo_restante(t_pcb* pcb);
bool solicitar_swap_in(t_pcb* pcb);
#endif // PLANIFICACION_H
