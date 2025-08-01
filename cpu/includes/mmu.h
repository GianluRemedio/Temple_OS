#ifndef MMU_H
#define MMU_H

#include "../includes/cpu_global.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <commons/temporal.h>
#include <commons/string.h>
#include <stdbool.h>

typedef struct {
    int pid;
    int pagina;
    int marco;
    char* timestamp; // Para LRU
} entrada_tlb;

typedef struct {
    int pid;
    int pagina;
    char* contenido;
    bool bit_uso;
    bool bit_modificado;
} entrada_cache;



void inicializar_tlb(int entradas, char* algoritmo);
void limpiar_tlb();
int buscar_en_tlb(int pid, int pagina);
void agregar_a_tlb(int pid, int pagina, int marco);
void limpiar_tlb_de_pid(int pid);

void inicializar_cache(int entradas, char* algoritmo);
void limpiar_cache();
char* buscar_en_cache(int pid, int pagina);
void agregar_a_cache(int pid, int pagina, char* nuevo_contenido, int offset, int longitud, bool modificado);
void actualizar_cache_si_modificada(int pid);
void limpiar_cache_de_pid(int pid);
void actualizar_memoria_con_pagina_modificada(int pid, int pagina, char* contenido);

int* obtener_entradas_niveles(int direccion_logica, int cantidad_niveles, int entradas_por_tabla, int* desplazamiento_out);
int traducir_direccion_logica(int direccion_logica, int pid);
int solicitar_marco_a_memoria(int pid, int* entradas, int niveles);
int potencia_entera(int base, int exponente);
void destruir_entrada_tlb(void* e);
void destruir_entrada_cache(void* e);
void escribir_directamente_en_memoria(int pid, int direccion_logica, char* valor);
#endif // MMU_H
