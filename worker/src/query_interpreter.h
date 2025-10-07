#ifndef QUERY_INTERPRETER_H_
#define QUERY_INTERPRETER_H_

#include "main.h"

typedef struct {
    char* path_query;
    uint32_t pc_inicial;
    uint32_t query_id;
    FILE* archivo_query; 
} t_query_args;

extern t_log* logger;
extern t_worker_config worker_config;
extern int conexion_storage;

extern sem_t sem_ejecutar_query;
extern pthread_mutex_t mutex_desalojo;
extern sem_t sem_desalojo;
extern bool desalojo_pendiente;
extern uint32_t pc_desalojo;
extern uint32_t current_query_id;

void atender_master();
void ejecutar_query(FILE* archivo, uint32_t pc_inicial, uint32_t query_id);
void ejecutar_instruccion(char* linea, uint32_t query_id);
t_instruccion* formatear_instruccion(char* instruccion_a_ejecutar);
void liberar_instruccion(t_instruccion* inst);

void instruccion_create(char* file_tag, uint32_t query_id);
void instruccion_truncate(char* file_tag, int tamanio, uint32_t query_id);
void instruccion_write(char* file_tag, int direccion, char* contenido, uint32_t query_id);
void instruccion_read(char* file_tag, int direccion, int tamanio, uint32_t query_id);
void instruccion_tag(char* origen, char* destino, uint32_t query_id);
void instruccion_commit(char* file_tag, uint32_t query_id);
void instruccion_flush(char* file_tag, uint32_t query_id);
void instruccion_delete(char* file_tag, uint32_t query_id);
void instruccion_end(uint32_t query_id);

bool parsear_file_tag(char* file_tag, char** file_name, char** tag_name);

#endif