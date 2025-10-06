#ifndef MAIN_H_
#define MAIN_H_

#include "utils/utils.h"
#include "utils/cliente.h"
#include "utils/serializacion.h"


void load_worker_config(char* path);
void liberar_worker();
void iniciar();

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
