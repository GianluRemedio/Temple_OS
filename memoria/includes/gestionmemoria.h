#ifndef GESTIONMEMORIA_H_
#define GESTIONMEMORIA_H_

#include "m_global.h"
bool hay_espacio_suficiente(int tamanio);
float porcentaje_memoria_ocupada();
int calcular_paginas_necesarias(int tamanio_proceso);
void liberar_proceso_memoria();
int obtener_tamanio_proceso(t_proceso_memoria* proceso);
void mostrar_barra_memoria();
void recibir_finalizacion_proceso(int socket_kernel);
void asignar_pagina_a_tabla(t_proceso_memoria* proceso, int pagina_fisica, int indice_pagina);
void sumar_acceso_tablas(t_proceso_memoria* proceso);
void liberar_recursos();
#endif