#include "query_interpreter.h"
#include "utils/serializacion.h"
#include <string.h>
#include <unistd.h>

void atender_master() {
    while(1) {
        paquete_t* pack = recibir_paquete(conexion_master);
        if(pack == NULL) {
            log_error(logger, "Fallo al recibir paquete de MASTER");
            break;
        }

        switch(pack->cod_op) {
            case EJECUTAR_QUERY: {
                char* path_query = payload_read_string(pack->payload);
                payload_read(pack->payload, &pc, sizeof(pc));
                uint32_t query_id;
                payload_read(pack->payload, &query_id, sizeof(query_id));
                
                char ruta_completa[512];
                snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s", 
                        worker_config.path_scripts, path_query);
                
                log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", 
                        query_id, ruta_completa);

                FILE* archivo_query = fopen(ruta_completa, "r");
                if(archivo_query == NULL) {
                    log_error(logger, "Query %d: No se pudo abrir el archivo: %s", 
                             query_id, ruta_completa);
                    free(path_query);
                    break;
                }
                
                ejecutar_query(archivo_query, pc, query_id);
                
                fclose(archivo_query);
                free(path_query);
                break;
            }
            default:
                log_warning(logger, "Tipo de paquete desconocido recibido de MASTER: %d", 
                           pack->cod_op);
                break;
        }
        payload_destroy(pack->payload);
        liberar_paquete(pack);
    }
}

void ejecutar_query(FILE* archivo, uint32_t pc_inicial, uint32_t query_id) {
    char linea[256];
    uint32_t pc_actual = 0;
    
    while(pc_actual < pc_inicial && fgets(linea, sizeof(linea), archivo) != NULL) {
        pc_actual++;
    }
    
    while(fgets(linea, sizeof(linea), archivo) != NULL) {
        linea[strcspn(linea, "\n")] = 0;
        
        log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", 
                 query_id, pc_actual, linea);

        ejecutar_instruccion(linea, query_id);
        
        log_info(logger, "## Query %d: - Instrucción realizada: %s", 
                 query_id, linea);
        
        pc_actual++;
        usleep(worker_config.retardo_memoria * 1000);
    }
}

void ejecutar_instruccion(char* linea, uint32_t query_id) {
    t_instruccion* inst = formatear_instruccion(linea);
    
    switch(inst->tipo) {
        case CREATE:
            instruccion_create(inst->parametro1, query_id);
            break;
        case TRUNCATE:
            instruccion_truncate(inst->parametro1, atoi(inst->parametro2), query_id);
            break;
        case WRITE:
            instruccion_write(inst->parametro1, atoi(inst->parametro2), 
                            inst->parametro3, query_id);
            break;
        case READ:
            instruccion_read(inst->parametro1, atoi(inst->parametro2), 
                           atoi(inst->parametro3), query_id);
            break;
        case TAG:
            instruccion_tag(inst->parametro1, inst->parametro2, query_id);
            break;
        case COMMIT:
            instruccion_commit(inst->parametro1, query_id);
            break;
        case FLUSH:
            instruccion_flush(inst->parametro1, query_id);
            break;
        case DELETE:
            instruccion_delete(inst->parametro1, query_id);
            break;
        case END:
            instruccion_end(query_id);
            break;  
        default:
            log_error(logger, "Instrucción no reconocida");
            break;   
    }
    liberar_instruccion(inst);
}

t_instruccion* formatear_instruccion(char* instruccion_a_ejecutar) {
    t_instruccion* inst = malloc(sizeof(t_instruccion));
    inst->tipo = -1;
    inst->parametro1 = NULL;
    inst->parametro2 = NULL;
    inst->parametro3 = NULL;
    
    char* copia_instruccion = strdup(instruccion_a_ejecutar);
    
    char* token = strtok(copia_instruccion, " ");
    if(token != NULL) 
        inst->tipo = string_a_instruccion(token);
    
    token = strtok(NULL, " ");
    if(token != NULL) 
        inst->parametro1 = strdup(token);
    
    token = strtok(NULL, " ");
    if(token != NULL) 
        inst->parametro2 = strdup(token);
    
    token = strtok(NULL, " ");
    if(token != NULL) 
        inst->parametro3 = strdup(token);
    
    free(copia_instruccion);
    return inst;
}

void liberar_instruccion(t_instruccion* inst) {
    if(inst->parametro1) free(inst->parametro1);
    if(inst->parametro2) free(inst->parametro2);
    if(inst->parametro3) free(inst->parametro3);
    free(inst);
}

void instruccion_create(char* file_tag, uint32_t query_id) {
    char* nombre_archivo;
    char* nombre_etiqueta;

    if(!parsear_file_tag(file_tag, &nombre_archivo, &nombre_etiqueta)) {
        log_error(logger, "Query %d: Formato inválido de ARCHIVO:ETIQUETA en CREATE: %s", 
                  query_id, file_tag);
        return;
    }

    payload_t* payload = payload_create(0);
    payload_add(payload, &query_id, sizeof(uint32_t));
    payload_add_string(payload, nombre_archivo);
    payload_add_string(payload, nombre_etiqueta);

    paquete_t* paquete = crear_paquete(OP_CREATE, payload);

    if(enviar_paquete(conexion_storage, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar CREATE a Storage", query_id);
        payload_destroy(payload);
        liberar_paquete(paquete);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    paquete_t* respuesta = recibir_paquete(conexion_storage);
    if(respuesta == NULL) {
        log_error(logger, "Query %d: No se recibió respuesta de Storage para CREATE", 
                  query_id);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    if(respuesta->cod_op == OP_EXITOSA) {
        log_info(logger, "## Query %d: - Instrucción realizada: CREATE", query_id);
        log_info(logger, "Query %d: CREATE exitoso para %s:%s", 
                 query_id, nombre_archivo, nombre_etiqueta);
    } else {
        log_error(logger, "Query %d: CREATE falló para %s:%s - Código: %d", 
                  query_id, nombre_archivo, nombre_etiqueta, respuesta->cod_op);
    }

    payload_destroy(respuesta->payload);
    liberar_paquete(respuesta);
    free(nombre_archivo);
    free(nombre_etiqueta);
}

void instruccion_truncate(char* file_tag, int tamanio, uint32_t query_id) {
    char* nombre_archivo;
    char* nombre_etiqueta;

    if (!parsear_file_tag(file_tag, &nombre_archivo, &nombre_etiqueta)) {
        log_error(logger, "Query %d: Formato inválido de ARCHIVO:ETIQUETA en TRUNCATE: %s", 
                  query_id, file_tag);
        return;
    }

    payload_t* payload = payload_create(0);
    payload_add(payload, &query_id, sizeof(uint32_t));         
    payload_add_string(payload, nombre_archivo);               
    payload_add_string(payload, nombre_etiqueta);              
    payload_add(payload, &tamanio, sizeof(int));               

    paquete_t* paquete = crear_paquete(OP_TRUNCATE, payload);
    if (enviar_paquete(conexion_storage, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar TRUNCATE a Storage", query_id);
        payload_destroy(payload);
        liberar_paquete(paquete);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    paquete_t* respuesta = recibir_paquete(conexion_storage);
    if (respuesta == NULL) {
        log_error(logger, "Query %d: No se recibió respuesta de Storage para TRUNCATE", 
                  query_id);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    if (respuesta->cod_op == OP_EXITOSA) {
        log_info(logger, "## Query %d: - Instrucción realizada: TRUNCATE", query_id);
        log_info(logger, "## %d - File Truncado %s:%s - Tamaño: %d", 
                 query_id, nombre_archivo, nombre_etiqueta, tamanio);
    } else {
        log_error(logger, "Query %d: TRUNCATE falló para %s:%s - Código: %d", 
                  query_id, nombre_archivo, nombre_etiqueta, respuesta->cod_op);
    }

    payload_destroy(respuesta->payload);
    liberar_paquete(respuesta);
    free(nombre_archivo);
    free(nombre_etiqueta);
}

void instruccion_write(char* tabla, int pos, char* valor, uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: WRITE", query_id);
}

void instruccion_read(char* tabla, int pos, int size, uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: READ", query_id);
}

void instruccion_tag(char* origen, char* destino, uint32_t query_id) {
    char* nombre_archivo_origen;
    char* nombre_etiqueta_origen;
    char* nombre_archivo_destino;
    char* nombre_etiqueta_destino;

    if (!parsear_file_tag(origen, &nombre_archivo_origen, &nombre_etiqueta_origen)) {
        log_error(logger, "Query %d: Formato inválido de origen en TAG: %s", 
                  query_id, origen);
        return;
    }

    if (!parsear_file_tag(destino, &nombre_archivo_destino, &nombre_etiqueta_destino)) {
        log_error(logger, "Query %d: Formato inválido de destino en TAG: %s", 
                  query_id, destino);
        free(nombre_archivo_origen);
        free(nombre_etiqueta_origen);
        return;
    }

    payload_t* payload = payload_create(0);
    payload_add(payload, &query_id, sizeof(uint32_t));                      
    payload_add_string(payload, nombre_archivo_origen);                    
    payload_add_string(payload, nombre_etiqueta_origen);                  
    payload_add_string(payload, nombre_archivo_destino);                 
    payload_add_string(payload, nombre_etiqueta_destino);                  

    paquete_t* paquete = crear_paquete(OP_TAG, payload);
    if (enviar_paquete(conexion_storage, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar TAG a Storage", query_id);
        payload_destroy(payload);
        liberar_paquete(paquete);
        free(nombre_archivo_origen);
        free(nombre_etiqueta_origen);
        free(nombre_archivo_destino);
        free(nombre_etiqueta_destino);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    paquete_t* respuesta = recibir_paquete(conexion_storage);
    if (respuesta == NULL) {
        log_error(logger, "Query %d: No se recibió respuesta de Storage para TAG", 
                  query_id);
        free(nombre_archivo_origen);
        free(nombre_etiqueta_origen);
        free(nombre_archivo_destino);
        free(nombre_etiqueta_destino);
        return;
    }

    if (respuesta->cod_op == OP_EXITOSA) {
        log_info(logger, "## Query %d: - Instrucción realizada: TAG", query_id);
        log_info(logger, "## %d - Tag creado %s:%s", 
                 query_id, nombre_archivo_destino, nombre_etiqueta_destino);
    } else {
        log_error(logger, "Query %d: TAG falló de %s:%s -> %s:%s - Código: %d", 
                  query_id, nombre_archivo_origen, nombre_etiqueta_origen, 
                  nombre_archivo_destino, nombre_etiqueta_destino, respuesta->cod_op);
    }

    payload_destroy(respuesta->payload);
    liberar_paquete(respuesta);
    free(nombre_archivo_origen);
    free(nombre_etiqueta_origen);
    free(nombre_archivo_destino);
    free(nombre_etiqueta_destino);
}

void instruccion_commit(char* file_tag, uint32_t query_id) {
    char* nombre_archivo;
    char* nombre_etiqueta;

    if (!parsear_file_tag(file_tag, &nombre_archivo, &nombre_etiqueta)) {
        log_error(logger, "Query %d: Formato inválido de ARCHIVO:ETIQUETA en COMMIT: %s", 
                  query_id, file_tag);
        return;
    }

    payload_t* payload = payload_create(0);
    payload_add(payload, &query_id, sizeof(uint32_t));         
    payload_add_string(payload, nombre_archivo);                
    payload_add_string(payload, nombre_etiqueta);               

    paquete_t* paquete = crear_paquete(OP_COMMIT, payload);
    if (enviar_paquete(conexion_storage, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar COMMIT a Storage", query_id);
        payload_destroy(payload);
        liberar_paquete(paquete);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    paquete_t* respuesta = recibir_paquete(conexion_storage);
    if (respuesta == NULL) {
        log_error(logger, "Query %d: No se recibió respuesta de Storage para COMMIT", 
                  query_id);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    if (respuesta->cod_op == OP_EXITOSA) {
        log_info(logger, "## Query %d: - Instrucción realizada: COMMIT", query_id);
        log_info(logger, "## %d - Commit realizado %s:%s", 
                 query_id, nombre_archivo, nombre_etiqueta);
    } else {
        log_error(logger, "Query %d: COMMIT falló para %s:%s - Código: %d", 
                  query_id, nombre_archivo, nombre_etiqueta, respuesta->cod_op);
    }

    payload_destroy(respuesta->payload);
    liberar_paquete(respuesta);
    free(nombre_archivo);
    free(nombre_etiqueta);
}

void instruccion_flush(char* tabla, uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", query_id);
}

void instruccion_delete(char* file_tag, uint32_t query_id) {
    char* nombre_archivo;
    char* nombre_etiqueta;

    if (!parsear_file_tag(file_tag, &nombre_archivo, &nombre_etiqueta)) {
        log_error(logger, "Query %d: Formato inválido de ARCHIVO:ETIQUETA en DELETE: %s", 
                  query_id, file_tag);
        return;
    }

    payload_t* payload = payload_create(0);
    payload_add(payload, &query_id, sizeof(uint32_t));          
    payload_add_string(payload, nombre_archivo);                
    payload_add_string(payload, nombre_etiqueta);               

    paquete_t* paquete = crear_paquete(OP_DELETE, payload);
    if (enviar_paquete(conexion_storage, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar DELETE a Storage", query_id);
        payload_destroy(payload);
        liberar_paquete(paquete);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    paquete_t* respuesta = recibir_paquete(conexion_storage);
    if (respuesta == NULL) {
        log_error(logger, "Query %d: No se recibió respuesta de Storage para DELETE", 
                  query_id);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    if (respuesta->cod_op == OP_EXITOSA) {
        log_info(logger, "## Query %d: - Instrucción realizada: DELETE", query_id);
        log_info(logger, "## %d - File eliminado %s:%s", 
                 query_id, nombre_archivo, nombre_etiqueta);
    } else {
        log_error(logger, "Query %d: DELETE falló para %s:%s - Código: %d", 
                  query_id, nombre_archivo, nombre_etiqueta, respuesta->cod_op);
    }

    payload_destroy(respuesta->payload);
    liberar_paquete(respuesta);
    free(nombre_archivo);
    free(nombre_etiqueta);
}

void instruccion_end(uint32_t query_id) {
    payload_t* payload = payload_create(0);
    payload_add(payload, &query_id, sizeof(uint32_t));  

    paquete_t* paquete = crear_paquete(OP_END, payload);
    if (enviar_paquete(conexion_master, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar END a Master", query_id);
        payload_destroy(payload);
        liberar_paquete(paquete);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    log_info(logger, "## Query %d: - Instrucción realizada: END", query_id);
    log_info(logger, "## %d - Query finalizada", query_id);
}

bool parsear_file_tag(char* file_tag, char** nombre_archivo, char** nombre_etiqueta) {
    char* separador = strchr(file_tag, ':');
    if(separador == NULL) {
        return false;
    }
    
    int longitud_archivo = separador - file_tag;
    *nombre_archivo = malloc(longitud_archivo + 1);
    strncpy(*nombre_archivo, file_tag, longitud_archivo);
    (*nombre_archivo)[longitud_archivo] = '\0';
    
    *nombre_etiqueta = strdup(separador + 1);
    
    return true;
}