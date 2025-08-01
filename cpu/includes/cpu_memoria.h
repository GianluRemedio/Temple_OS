#ifndef CPU_MEMORIA_H_
#define CPU_MEMORIA_H_

#include "cpu_global.h"


void atender_cpu_memoria();
void fetch_instruccion(int pid, int pc);
char* recibir_instruccion();
void enviar_nombre_a_memoria();
void recibir_variables_para_traduccion_de_direcciones();
#endif