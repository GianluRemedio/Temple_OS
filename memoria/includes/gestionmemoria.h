#ifndef GESTIONMEMORIA_H_
#define GESTIONMEMORIA_H_

#include "m_global.h"

bool hay_espacio_suficiente(int tamanio);
float porcentaje_memoria_ocupada();
int calcular_paginas_necesarias(int tamanio_proceso);
void liberar_proceso_memoria();
int obtener_tamanio_proceso(t_proceso_memoria* proceso);
void mostrar_barra_memoria();
#endif