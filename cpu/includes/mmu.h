#ifndef MMU_H
#define MMU_H

#include "../includes/cpu_global.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

int* obtener_entradas_niveles(int direccion_logica, int cantidad_niveles, int entradas_por_tabla, int* desplazamiento_out);
int traducir_direccion_logica(int direccion_logica, int pid);
int solicitar_marco_a_memoria(int pid, int* entradas, int niveles);
int potencia_entera(int base, int exponente);
#endif // MMU_H
