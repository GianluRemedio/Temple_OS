#include <../includes/gestionmemoria.h>

// (tamanio % TAM_PAGINA != 0 ? 1 : 0); que hace eso?
//
//tamanio % TAM_PAGINA calcula el residuo cuando tamanio se divide por TAM_PAGINA.
//Si el residuo no es 0, significa que el proceso no ocupa un número exacto de páginas.
//Entonces, ? 1 : 0 agrega una página adicional para cubrir los datos restantes.
//Ejemplo: 📌 Supongamos que TAM_PAGINA = 64 y queremos asignar tamanio = 130 bytes.
//130 / 64 = 2 páginas completas.
//130 % 64 = 2 bytes sobrantes.
//Como sobra espacio, necesitamos una tercera página.
// Por eso esta expresión garantiza que siempre reservas la cantidad correcta de páginas.



bool hay_espacio_suficiente(int tamanio) {
    int paginas_necesarias = tamanio / TAM_PAGINA + (tamanio % TAM_PAGINA != 0 ? 1 : 0);
    int paginas_libres = 0;

    for (int i = 0; i < TAM_MEMORIA / TAM_PAGINA; i++) {
        if (tabla_paginas[i].libre) {
            paginas_libres++;
        }
        if (paginas_libres >= paginas_necesarias) {
            return true;
        }
    }
    return false;
}

float porcentaje_memoria_ocupada() {
    int paginas_ocupadas = 0;
    int total_paginas = TAM_MEMORIA / TAM_PAGINA;

    for (int i = 0; i < total_paginas; i++) {
        if (!tabla_paginas[i].libre) {
            paginas_ocupadas++;
        }
    }

    return (float) paginas_ocupadas / total_paginas * 100;  //  Calcula el porcentaje
}

int calcular_paginas_necesarias(int tamanio_proceso) {
    return (tamanio_proceso + TAM_PAGINA - 1) / TAM_PAGINA;  //  Redondea hacia arriba
}
void liberar_proceso_memoria(t_proceso_memoria* proceso) {
    for (int i = 0; i < list_size(proceso->tabla_paginas); i++) {
        t_pagina* pagina = list_get(proceso->tabla_paginas, i);
        pagina->libre = true;  // Marcar la página como disponible
    }

    list_destroy(proceso->tabla_paginas);
    free(proceso);
    log_info(memoria_logger, "Proceso %d eliminado y memoria liberada.", proceso->pid);
}
int obtener_tamanio_proceso(t_proceso_memoria* proceso) {
    return proceso->paginas * TAM_PAGINA;  //  Multiplica el número de páginas por el tamaño de cada página
}

void mostrar_barra_memoria() {
    int total_barras = 20;  // Número de bloques en la barra
    float porcentaje = porcentaje_memoria_ocupada();
    int barras_ocupadas = (porcentaje / 100.0) * total_barras;

    printf("Memoria: [");
    for (int i = 0; i < total_barras; i++) {
        if (i < barras_ocupadas) {
            printf("█");  // Parte ocupada
        } else {
            printf("-");  // Parte libre
        }
    }
    printf("] %.2f%%\n", porcentaje);
}