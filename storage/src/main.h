#ifndef MAIN_H_
#define MAIN_H_

#include "utils/utils.h"
#include "utils/servidor.h"
#include "utils/serializacion.h"


void load_storage_config(char* path);
void liberar_storage();

typedef struct {
    char* puerto_escucha;
    char* fresh_start;
    char* punto_montaje;
    int retardo_operacion;
    int retardo_acceso_bloque;
    char* log_level;
} t_storage_config;

typedef struct{
    int id;
    int conexion_worker;    
} t_worker;


#endif
