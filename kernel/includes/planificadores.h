#ifndef PLANIFICACION_H
#define PLANIFICACION_H

#include "kernel.h"
#include "k_global.h"
#include "pcb.h"
#include "kernel_procesos.h"
#include "kernel_cpu_dispatch.h"
#include <time.h>

// Hilos de planificación
void* planificador_largo_plazo(void* _);
void* planificador_corto_plazo(void* _);

// Funciones auxiliares
bool solicitar_inicio_proceso(t_pcb* pcb);
t_cpu* obtener_cpu_libre();


#endif // PLANIFICACION_H
