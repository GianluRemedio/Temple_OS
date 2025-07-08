#ifndef INICIAR_CPU_H_
#define INICIAR_CPU_H_

#include "cpu_global.h"
#include "iniciar_cpu.h"
#include "mmu.h"
#include <unistd.h>
#include <limits.h>
#include <libgen.h>
void inicializar_cpu();
void iniciar_loggers();
void iniciar_config();

#endif