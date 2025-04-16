#include "memoria.h"

int main(int argc, char* argv[]) {
    //INICIAR MEMORIA
    iniciar_memoria();
    //INICIAR SERVIDOR CPU
     puerto_escucha_cpu_fd= iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
    //INICIAR SERVIDOR KERNEL
     puerto_escucha_kernel_fd = iniciar_servidor(PUERTO_ESCUCHA, memoria_logger);
}
