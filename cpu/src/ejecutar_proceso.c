#include "../includes/ejecutar_proceso.h"

void* ejecutar_proceso() {
    log_info(cpu_logger, "Ejecutando proceso con PID: %d y PC inicial: %d", pid_ejecutando, program_counter);

    while (ejecutando_proceso) {
        log_info(cpu_debug_logger, "haciendo fetch para pid %d - obteniendo instruccion %d", pid_ejecutando, program_counter);
        fetch_instruccion();
        int cod_op = recibir_operacion(socket_memoria_fd);
        if (cod_op == FETCH_INSTRUCCION_RESPUESTA) {
            char* instruccion = recibir_instruccion();
            char* operacion = leer_palabra(instruccion, 0);

            if (operacion == NULL) {
                log_error(cpu_logger, "No se pudo leer la operación.");
                free(instruccion);
                break;
            }

            if (strcmp(operacion, "NOOP") == 0) {
                // No hacer nada
            } else if (strcmp(operacion, "GOTO") == 0) {
                char* nuevo_pc_str = leer_palabra(instruccion, 1);
                int nuevo_pc = atoi(nuevo_pc_str);
                free(nuevo_pc_str);
                program_counter = nuevo_pc;
                log_info(cpu_logger, "Cambiando PC a %d", program_counter);
                free(operacion);
                free(instruccion);
                continue;
            } else if (strcmp(operacion, "READ")==0){

            } else if (strcmp(operacion, "WRITE")==0){

            }

            //zona de syscalls
            else if (strcmp(operacion, "DUMP")==0){

            }
            else if (strcmp(operacion, "INIT_PROC")==0){
                char* nombre_archivo = leer_palabra(instruccion, 1);
                char* tamanio_str = leer_palabra(instruccion, 2);
                int tamanio = atoi(tamanio_str);
                enviar_syscall_iniciar_proceso_a_kernel(pid_ejecutando, nombre_archivo, tamanio);
                free(tamanio_str);
                free(nombre_archivo);
            }
            else if (strcmp(operacion, "IO") == 0) {
                char* dispositivo = leer_palabra(instruccion, 1);
                char* tiempo_str = leer_palabra(instruccion, 2);
                log_info(cpu_logger, "Esperando I/O en dispositivo %s durante %s ms", dispositivo, tiempo_str);
                int tiempo = atoi(tiempo_str);
                //hacer_syscall_io
                enviar_syscall_de_io_a_kernel(pid_ejecutando, program_counter, dispositivo, tiempo);
                free(dispositivo);
                free(tiempo_str);
                ejecutando_proceso = false;
                break;
            } else if (strcmp(operacion, "EXIT") == 0) {
                log_info(cpu_logger, "Proceso %d finalizado.", pid_ejecutando);
                enviar_syscall_de_finalizacion_proceso_a_kernel(pid_ejecutando);
                free(operacion);
                free(instruccion);
                ejecutando_proceso = false;
                break;
            }
            else {
                log_error(cpu_logger, "Instrucción desconocida: %s", operacion);
            }

        free(operacion);
        free(instruccion);
        //FALTA AGREGAR PARA CHECKEAR INTERRUPCIONES
        program_counter++;
        //provisional, por si falla, para que no se quede en un bucle infinito
        if (program_counter>10){
            log_info(cpu_logger, "Se ha alcanzado el límite de instrucciones. Finalizando proceso.");
            ejecutando_proceso = false;
            enviar_syscall_de_finalizacion_proceso_a_kernel(pid_ejecutando);
            break;
        }

        }
        else {
            log_error(cpu_logger, "Error al recibir la instrucción de Memoria. Código de operación: %d", cod_op);
            return NULL;
        }
    }

    return NULL;
}


char* leer_palabra(char* instruccion, int palabra_numero) {
    // Divide la instrucción por espacios
    char** partes = string_split(instruccion, " ");

    if (partes == NULL || partes[palabra_numero] == NULL) {
        return NULL;
    }

    char* palabra = strdup(partes[palabra_numero]); // Copiamos la primera palabra

    string_array_destroy(partes); // Liberamos el array de strings
    return palabra;
}
