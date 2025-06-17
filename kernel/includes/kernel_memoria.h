#ifndef KERNEL_MEMORIA_H_
#define KERNEL_MEMORIA_H_

#include "k_global.h"
#include "pcb.h"
#include "kernel_procesos.h"
void atender_kernel_memoria();
void pedido_de_inicializacion_de_proceso(t_pcb* pcb, int memoria_fd);
void recibir_confirmacion_inicializacion(int socket_memoria, t_pcb* pcb);
void handshake_memoria();
void pedido_de_swap_in(t_pcb* pcb, int memoria_fd);
#endif