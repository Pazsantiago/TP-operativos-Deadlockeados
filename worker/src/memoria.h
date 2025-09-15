#ifndef MEMORIA_H_
#define MEMORIA_H_

#include <utils/utils.h>

//Estructura de una página
typedef struct{
    uint32_t numero_pagina;
    uint32_t marco;
    bool presente;
    bool modificado;
    bool uso;
    unsigned long tiempo; //LRU
}t_pagina;

//Estructura de una tabla de páginas por File:Tag
typedef struct{
    char* file;
    char* tag;
    t_list* paginas;
}t_tabla_paginas;

// configuración de la memoria interna
typedef struct{
    void* memoria;
    uint32_t tam_memoria;
    uint32_t tam_pagina;
    uint32_t cant_marcos;
    bool* marcos_ocupados; //bitmap
    t_list* tabla_paginas;
    uint32_t puntero_clock;
}t_memoria_interna;

t_memoria_interna* crear_memoria(uint32_t tam_memoria, uint32_t tam_pagina);
void destruir_memoria(t_memoria_interna* memoria);

void cargar_pagina(t_memoria_interna* memoria, char* file, char* tag, int nro_pagina);
int buscar_marco_libre(t_memoria_interna* memoria);
int buscar_marco_lru(t_memoria_interna* memoria);
int buscar_marco_clok_m(t_memoria_interna* memoria);
void mostrar_estado_pagina(t_memoria_interna* memoria);
t_pagina* iniciar_pagina(t_memoria_interna* memoria, char* file, char* tag, int marco, int nro_pagina);
t_tabla_paginas* traer_tabla(t_memoria_interna* memoria, char* file, char* tag);
t_pagina* leer_memoria(t_memoria_interna* memoria, char* file, char* tag, uint32_t nro_pagina);
void escribir_memoria(t_memoria_interna* memoria, char* file, char* tag, uint32_t nro_pagina, void* dato, uint32_t size);

#endif