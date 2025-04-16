#include "io.h"

int main(int argc, char* argv[]) {
    //iniciar io
    iniciar_io();

    conexion= crear_conexion_cliente(IP_KERNEL, PUERTO_KERNEL);

}
