#ifndef KERNEL_IO_H_
#define KERNEL_IO_H_

#include "k_global.h"
#include "kernel_procesos.h"

t_io* buscar_io_por_nombre(char* nombre_io);
void* atender_kernel_io(void* arg);
void recibir_nombre_io(int socket);
void enviar_bloqueo_io(int socket,int pid, int tiempo_bloqueo);
t_io* buscar_io_por_socket(int socket);
void liberar_io(t_io* io);
void recibir_fin_io(int socket);
void manejar_desconexion_io(int socket);
#endif