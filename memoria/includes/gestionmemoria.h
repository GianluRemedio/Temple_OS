#ifndef GESTIONMEMORIA_H_
#define GESTIONMEMORIA_H_

#include "m_global.h"
#include "memoria_kernel.h"
t_proceso_memoria* buscar_proceso_por_pid(int pid);
bool hay_espacio_suficiente(int tamanio);
float porcentaje_memoria_ocupada();
int calcular_paginas_necesarias(int tamanio_proceso);
void liberar_proceso_memoria(t_proceso_memoria* proceso, int cod_op);
void liberar_marcos(t_tabla_paginas* tabla);
int obtener_tamanio_proceso(t_proceso_memoria* proceso);
//void mostrar_barra_memoria();
void recibir_finalizacion_proceso(int socket_kernel);
void asignar_pagina_a_tabla(t_proceso_memoria* proceso, int pagina_fisica, int indice_pagina);
void sumar_acceso_tablas(t_proceso_memoria* proceso);
void liberar_recursos();
int swap_out(int pid);
int swap_in(int pid);
t_swap_index* buscar_index_swap(int pid);
void eliminar_index_swap(int pid);
void realizar_memory_dump(int socket);
void enviar_respuesta_memory_dump(int respuesta, int socket);
void asignar_marcos_a_proceso(t_tabla_paginas* tabla, int* paginas_asignadas, int paginas_necesarias);
#endif