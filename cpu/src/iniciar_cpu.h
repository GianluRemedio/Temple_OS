#ifndef INICIAR_CPU_H_
#define INICIAR_CPU_H_


#include "cpu_global.h"
#include <arpa/inet.h>


void cargar_config(char* path_config);
//int conectar_a_servidor(char* ip, int puerto, char* nombre);
int get_log_level_from_string(const char* level);


#endif