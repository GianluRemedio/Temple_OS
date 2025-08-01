#ifndef INICIAR_M_H_
#define INICIAR_M_H_

#include "m_global.h"
#include <math.h>
#include <unistd.h>
#include <limits.h>
#include <libgen.h>

void iniciar_memoria();
void iniciar_loggers();
void iniciar_config();
void iniciar_paginas();
void inicializar_tablas_paginacion(t_proceso_memoria* proceso);
void crear_subtabla(t_entrada_tabla* entrada, int nivel_actual);

void crear_ruta_para_pagina(t_tabla_paginas* tabla_raiz, int nro_pagina);
#endif