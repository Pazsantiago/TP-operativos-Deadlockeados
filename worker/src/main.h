#ifndef MAIN_H_
#define MAIN_H_

#include "utils/utils.h"
#include "utils/cliente.h"
#include "utils/serializacion.h"


void load_worker_config(char* path);
void liberar_worker();

typedef struct {
    char* ip_master;
    char* puerto_master;
    char* ip_storage;
    char* puerto_storage;
    int tam_memoria;
    int retardo_memoria;
    char* algoritmo_reemplazo;
    char* path_scripts;
    char* log_level;
} t_worker_config;


#endif
