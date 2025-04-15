#include "io.h"

int main(int argc, char* argv[]) {
    //saludar("io");
    //return 0;
    io_logger = log_create("io.log", "CL,LOG", 1, LOG_LEVEL_INFO);
    if(io_logger == NULL){
        perror("Log Nulo. No se pudo crear o encontrar el archivo");
        exit(EXIT_FAILURE);
    }
    io_log_debug = log_create("io.log", "CL,LOG", 1, LOG_LEVEL_TRACE);
    if(io_log_debug == NULL){
        perror("Log Nulo. No se pudo crear o encontrar el archivo");
        exit(EXIT_FAILURE);
    }
    io_config = config_create("./io.config");
    if(io_config == NULL){
        perror("Error al intentar cargar el config.");
        exit(EXIT_FAILURE);
    }

    IP_KERNEL = config_get_string_value(io_config , "IP_KERNEL");
    PUERTO_KERNEL =config_get_string_value(io_config , "PUERTO_KERNEL");
    LOG_LEVEL = config_get_string_value(io_config , "LOG_LEVEL");
    if(IP_KERNEL == NULL || PUERTO_KERNEL == NULL || LOG_LEVEL == NULL){
        perror("Error al intentar cargar el config.");
        exit(EXIT_FAILURE);
    }
    int conexion= crear_conexion_cliente(IP_KERNEL, PUERTO_KERNEL);

}
