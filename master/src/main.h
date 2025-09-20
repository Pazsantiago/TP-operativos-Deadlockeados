#ifndef MAIN_H_
#define MAIN_H_

#include "utils/utils.h"
#include "utils/servidor.h"
#include "utils/serializacion.h"

typedef struct {
    char* puerto_escucha;
    char* algoritmo_planificacion;
    int tiempo_aging;
    char* log_level;
} t_master_config;

typedef struct{
    int id;
    int conexion_qc;    
} t_qc;

typedef struct{
    int id;
    int conexion_worker;    
} t_worker;

void load_master_config(char* path);
void liberar_master();
void* aceptar_conexiones();
t_qc* crear_referencia_a_qc(int id, int socket);
void* atender_qc(void* s);
t_worker* crear_referencia_a_worker(int id, int socket);
void* atender_worker(void* s);

#endif
