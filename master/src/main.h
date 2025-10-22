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
    char* path;
    int prioridad;
    estado_query_t estado;
    int worker_asignado;
} t_query;

typedef struct{
    int id;
    int conexion_qc;
    t_query* query_asociada;    
} t_qc;

typedef struct{
    int id;
    int conexion_worker;  
    estado_worker_t estado;
    int query_actual;  
} t_worker;

typedef enum{
    READY,
    EXEC,
    EXIT
} estado_query_t;

typedef enum{
    LIBRE,
    OCUPADO
} estado_worker_t;

void load_master_config(char* path);
void liberar_master();
void* aceptar_conexiones();
t_qc* crear_referencia_a_qc(int id, int socket);
void* atender_qc(void* s);
t_worker* crear_referencia_a_worker(int id, int socket);
void* atender_worker(void* s);
void* planificador_fifo();
t_worker* buscar_worker_libre();
void asignar_a_worker(t_query* q, t_worker worker_libre);
void enviar_query_a_worker(t_worker* worker, t_query* query);

#endif
