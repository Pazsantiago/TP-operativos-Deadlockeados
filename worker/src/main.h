#ifndef MAIN_H_
#define MAIN_H_

#include "utils/utils.h"
#include "utils/cliente.h"
#include "utils/serializacion.h"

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


extern t_config* config;
extern t_worker_config worker_config;
extern t_log* logger;
extern t_log* logger_de_comunicacion;
extern int conexion_master, conexion_storage, id_worker;
extern uint32_t pc;


void load_worker_config(char* path);
void liberar_worker();
void iniciar();
void atender_master();

#endif