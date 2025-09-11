#ifndef MAIN_H_
#define MAIN_H_

#include "utils/utils.h"
#include "utils/servidor.h"
#include "utils/serializacion.h"


void load_master_config(char* path);
void liberar_master();

typedef struct {
    char* puerto_escucha;
    char* algoritmo_planificacion;
    int tiempo_aging;
    char* log_level;
} t_master_config;

#endif
