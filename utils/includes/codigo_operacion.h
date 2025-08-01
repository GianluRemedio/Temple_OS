#ifndef CODIGOS_OPERACION_H_
#define CODIGOS_OPERACION_H_

//mensaje de control
#define DESCONEXION -1
#define FETCH_INSTRUCCION_RESPUESTA 101
#define RESPUESTA_ESCRITURA 405
typedef enum
{
	ENVIAR_NOMBRE_DE_IO_A_KERNEL,//[char* nombre_io]
	BLOQUEAR_DISPOSITIVO_IO,//[int pid, int tiempo_bloqueo]
    ENVIAR_NOMBRE_DE_DISPATCH_A_KERNEL, // [char* nombre_dispatch]
	ENVIAR_NOMBRE_DE_INTERRUPT_A_KERNEL, // [char* nombre_interrupt]
    FIN_IO, // [int pid]
    // Kernel y Memoria
    HANDSHAKE_K_M,
    INICIALIZAR_PROCESO,//[int pid, int tamanio, char* nombre_archivo_pseudocodigo]le consulto a memoria si puedo mandar proceso a ready
    CONFIRMAR_INICIALIZACION,//[int confirmacion, int pid] memoria avisa a kernel si pudo o no inicializar el proceso, 1=ok, 0=falta espacio
    FINALIZAR_PROCESO, //[int pid] kernel le avisa a memoria que el proceso finalizo
    CONFIRMAR_FINALIZACION,//[int confirmacion] memoria avisa a kernel si pudo o no finalizar el proceso, 1=ok, 0=error
    SUSPENDER_PROCESO,
    CONFIRMAR_SUSPENSION, //[int confirmacion] memoria avisa a kernel si pudo o no suspender el proceso, 1=ok, 0=error
    DES_SUSPENDER_PROCESO,
    CONFIRMAR_DES_SUSPENCION,//[int confirmacion] memoria avisa a kernel si pudo o no suspender el proceso, 1=ok, 0=error
    MEMORY_DUMP,
    RESPUESTA_MEMORY_DUMP,
    // CPU a Memoria
    LEER_MEMORIA,
    RESPUESTA_LECTURA,
    ESCRIBIR_MEMORIA,
    //RESPUESTA_ESCRITURA,
    RESPUESTA_ESCRITURA_OK,
    RESPUESTA_ESCRITURA_ERROR,
    FETCH_INSTRUCCION,
    //FETCH_INSTRUCCION_RESPUESTA,
    OBTENER_MARCO_PAGINA,
    HANDSHAKE_C_M,
    VARIABLES_PARA_CALCULO_DIRECCIONES,//[int cantidad_niveles,int entradas_por_tabla, int tam_pagina]
    SOLICITAR_MARCO,
    RESPUESTA_MARCO,
    // Kernel y CPU
    EJECUTAR_PROCESO,
    DESALOJAR_PROCESO,
    FINALIZO_PROCESO, //[int pid] CPU le avisa a kernel que finalizo el proceso
    CONFIRMACION_DESALOJO,//[int pid,int pc]
    // Mensajes de control
    SYSCALL_IO, // [int pid, int program_counter, int tiempo_bloqueo, char* nombre_io]
    SYSCALL_INIT_PROC, // [int pid, char* nombre_archivo, int tamanio]
    SYSCALL_DUMP_MEMORY,
    OPERACION_DESCONOCIDA,

}op_code;



#endif
