#include "../includes/cpu.h"
pthread_mutex_t mutex_interrupcion = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_hablar_con_memoria = PTHREAD_MUTEX_INITIALIZER;
t_interrupcion interrupcion_actual = { .hay_interrupcion = false, .socket = -1, .pid = -1 };

void manejar_ctrl_c(int sig) {
    printf("\nSe recibió Ctrl+C (SIGINT). Cerrando CPU...\n");
    liberar_recursos();
    exit(EXIT_SUCCESS);
}

int main(int argc, char* argv[]) {
    
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <nombre_cpu>\n", argv[0]);
        return EXIT_FAILURE;
    }
    nombre_cpu = argv[1];
    inicializar_cpu();
    signal(SIGINT, manejar_ctrl_c);  
    
    //UNIRSE A MEMORIA
    socket_memoria_fd = crear_conexion_cliente(IP_MEMORIA, PUERTO_MEMORIA);
    //UNIRSE A KERNEL DISPATCH
    cl_dispatch_fd = crear_conexion_cliente(IP_KERNEL, PUERTO_ESCUCHA_DISPATCH);
    // UNIRSE A KERNEL INTERRUPT
    cl_interrupt_fd = crear_conexion_cliente(IP_KERNEL, PUERTO_ESCUCHA_INTERRUPT);
    if (cl_dispatch_fd == -1 || cl_interrupt_fd == -1) {
    log_error_seguro(cpu_logger, "Error al conectar con el kernel.");
    return EXIT_FAILURE;
    }

    log_info_seguro(cpu_logger, "CPU iniciada");
    enviar_nombre_a_memoria();
    recibir_variables_para_traduccion_de_direcciones();
    if(ENTRADAS_POR_TABLA==-1 || TAM_PAGINA==-1|| CANTIDAD_NIVELES==-1){
        log_error_seguro(cpu_logger, "Error, no se completaron las variables para la traduccion de direcciones");
        return -1;
    }
    enviar_nombre_a_kernel_dispatch();
    enviar_nombre_a_kernel_interrupt();
    //Atender los mensajes de kernel - DISPATCH
    pthread_t hilo_kernel_dispatch;
    pthread_create(&hilo_kernel_dispatch,NULL,(void*)atender_cpu_kernel_dispatch,NULL);
    pthread_detach(hilo_kernel_dispatch);
    //Atender los mensajes de Kernel - INTERRUPT
    pthread_t hilo_kernel_interrupt;
    pthread_create(&hilo_kernel_interrupt,NULL,(void*)atender_cpu_kernel_interrupt,NULL);
    pthread_join(hilo_kernel_interrupt, NULL);

    //Liberar recursos
    

    return 0;
}

void liberar_recursos(){
    config_destroy(cpu_config);
    log_destroy(cpu_logger);
    list_destroy_and_destroy_elements(tlb, free);
    list_destroy_and_destroy_elements(cache, (void*) destruir_entrada_cache);
    pthread_mutex_destroy(&mutex_hablar_con_memoria);
    pthread_mutex_destroy(&mutex_contexto_proceso);
    pthread_mutex_destroy(&mutex_interrupcion);
    pthread_mutex_destroy(&mutex_hilo_ejecutar);
}

