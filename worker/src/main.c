#include "main.h"
#include <memoria.h>

t_config* config;
t_worker_config worker_config;
t_log* logger;
t_log* logger_de_comunicacion;
int conexion_master, conexion_storage, id_worker;
uint32_t pc;

int main(int argc, char* argv[]) {
    if(argc < 3) {
    fprintf(stderr, "Uso: %s <archivo_config> <id_worker>\n", argv[0]);
    exit(EXIT_FAILURE);
    }
    printf("=== INICIANDO WORKER ===\n");

    // iniciamos la config
    load_worker_config("worker.config");

    //iniciamos los loggers
    logger = iniciar_logger("worker.log", "WORKER", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("worker_debug.log", "WORKER", 1, LOG_LEVEL_DEBUG);

    if(mkdir(worker_config.path_scripts, 0755) == -1 && errno != EEXIST) {
        fprintf(stderr, "Error al crear el directorio %s: %s\n", 
                worker_config.path_scripts, strerror(errno));
        exit(EXIT_FAILURE);
    }

    //WORKER intenta conectarse con MASTER
    conexion_master = conectarse_a_modulo("MASTER", worker_config.ip_master, worker_config.puerto_master, WORKER_CON_MASTER, logger_de_comunicacion);

    //WORKER intenta conectarse con STORAGE
    conexion_storage = conectarse_a_modulo("STORAGE", worker_config.ip_storage, worker_config.puerto_storage, WORKER_CON_STORAGE, logger_de_comunicacion);
      
    int id_worker = atoi(argv[2]);
    payload_t* payload = payload_create(sizeof(id_worker)); 
    payload_add(payload, &id_worker, sizeof(id_worker));
    paquete_t* pack = crear_paquete(MANDAR_ID, payload);

    if(enviar_paquete(conexion_master, pack) != OK){
        printf("fallo al enviar el paquete a memoria");
        exit(EXIT_FAILURE);
    }

    payload_destroy(payload);
    liberar_paquete(pack);
    iniciar();

    //liberar_qc();  

    return 0;
}

void load_worker_config(char* path) {

    config = iniciar_config(path);

    if(config == NULL) {
        fprintf(stderr, "Config invalido!\n");
        exit(EXIT_FAILURE);
    }

    worker_config.ip_master = config_get_string_value(config,"IP_MASTER");
    worker_config.puerto_master = config_get_string_value(config,"PUERTO_MASTER");
    worker_config.ip_storage = config_get_string_value(config,"IP_STORAGE");
    worker_config.puerto_storage = config_get_string_value(config,"PUERTO_STORAGE");
    worker_config.tam_memoria = config_get_int_value(config,"TAM_MEMORIA");
    worker_config.retardo_memoria = config_get_int_value(config,"RETARDO_MEMORIA");
    worker_config.algoritmo_reemplazo = config_get_string_value(config,"ALGORITMO_REEMPLAZO");
    worker_config.path_scripts = config_get_string_value(config,"PATH_SCRIPTS");
    worker_config.log_level = config_get_string_value(config,"LOG_LEVEL");
}

void liberar_worker() {
    close(conexion_master);
    close(conexion_storage);
    log_destroy(logger);
    log_destroy(logger_de_comunicacion);
    config_destroy(config);
}

void iniciar() {
    pthread_t escuchaMaster;
    pthread_create(&escuchaMaster, NULL, (void *)atender_master, NULL);
    pthread_join(escuchaMaster, NULL);
}

void atender_master() {
    while(1) {
        paquete_t* pack = recibir_paquete(conexion_master);
        if(pack == NULL) {
            log_error(logger, "Fallo al recibir paquete de MASTER");
        }

        switch(pack->cod_op) {
            case EJECUTAR_QUERY: {
                char* path_query = payload_read_string(pack->payload);
                payload_read(pack->payload, &pc, sizeof(pc));
                uint32_t query_id;
                payload_read(pack->payload, &query_id, sizeof(query_id));
                
                char ruta_completa[512];
                snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s", worker_config.path_scripts, path_query);
                
                log_info(logger, "## Query %d: Se recibe la Query. El path de operaciones es: %s", query_id, ruta_completa);

                FILE* archivo_query = fopen(ruta_completa, "r");
                if(archivo_query == NULL) {
                    log_error(logger, "Query %d: No se pudo abrir el archivo: %s", query_id, ruta_completa);
                    free(path_query);
                    break;
                }
                
                ejecutar_query(archivo_query, pc, query_id);
                
                fclose(archivo_query);
                free(path_query);

                break;
            }
            default:
                log_warning(logger, "Tipo de paquete desconocido recibido de MASTER: %d", pack->cod_op);
                break;
        }
        payload_destroy(pack->payload);
        liberar_paquete(pack);
    }
}


void ejecutar_query(FILE* archivo, uint32_t pc_inicial, uint32_t query_id) {
    char linea[256];
    uint32_t pc_actual = 0;
    
    // para fijarse que el pc a leer sea el correcto
    while(pc_actual < pc_inicial && fgets(linea, sizeof(linea), archivo) != NULL) {
        pc_actual++;
    }
    
    //linea por linea
    while(fgets(linea, sizeof(linea), archivo) != NULL) {
        // saca el salto de linea
        linea[strcspn(linea, "\n")] = 0;
        
        log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_id, pc_actual, linea);

        ejecutar_instruccion(linea, query_id);
        
        log_info(logger, "## Query %d: - Instrucción realizada: %s", query_id, linea);
        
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
            instruccion_write(inst->parametro1, atoi(inst->parametro2), inst->parametro3, query_id);
            break;

        case READ:
            instruccion_read(inst->parametro1, atoi(inst->parametro2), atoi(inst->parametro3), query_id);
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
    if(inst->parametro4) free(inst->parametro4);
    free(inst);
}

void instruccion_create(char* file_tag, uint32_t query_id) {
    char* nombre_archivo;
    char* nombre_etiqueta;

    // parsea para que cumpla con FILE:TAG
    if(!parsear_file_tag(file_tag, &nombre_archivo, &nombre_etiqueta)) {
        log_error(logger, "Query %d: Formato inválido de ARCHIVO:ETIQUETA en CREATE: %s", 
                  query_id, file_tag);
        return;
    }

    uint32_t size = sizeof(uint32_t); 
    size += sizeof(uint32_t) + strlen(nombre_archivo) + 1; 
    size += sizeof(uint32_t) + strlen(nombre_etiqueta) + 1; 

    payload_t* payload = payload_create(size);
    payload_add(payload, &query_id, sizeof(uint32_t));
    payload_add_string(payload, nombre_archivo);
    payload_add_string(payload, nombre_etiqueta);

    paquete_t* paquete = crear_paquete(OP_CREATE, payload);

    if(enviar_paquete(conexion_storage, paquete) != OK) {
        log_error(logger, "Query %d: Error al enviar CREATE a Storage", query_id);
        free(nombre_archivo);
        free(nombre_etiqueta);
        payload_destroy(payload);
        liberar_paquete(paquete);
        return;
    }

    payload_destroy(payload);
    liberar_paquete(paquete);

    paquete_t* respuesta = recibir_paquete(conexion_storage);
    if(respuesta == NULL) {
        log_error(logger, "Query %d: No se recibió respuesta de Storage para CREATE", query_id);
        free(nombre_archivo);
        free(nombre_etiqueta);
        return;
    }

    if(respuesta->cod_op == OP_EXITOSA) {
        log_info(logger, "Query %d: CREATE exitoso para %s:%s", 
                 query_id, nombre_archivo, nombre_etiqueta);
    } else {
        log_error(logger, "Query %d: CREATE falló para %s:%s", 
                  query_id, nombre_archivo, nombre_etiqueta);
    }

    payload_destroy(respuesta->payload);
    liberar_paquete(respuesta);
    free(nombre_archivo);
    free(nombre_etiqueta);
}

void instruccion_truncate(char* tabla, int tamanio, uint32_t query_id) {
    // lógica de TRUNCATE...
    log_info(logger, "## Query %d: - Instrucción realizada: TRUNCATE", query_id);
}

void instruccion_write(char* tabla, int pos, char* valor, uint32_t query_id) {
    // lógica de WRITE...
    log_info(logger, "## Query %d: - Instrucción realizada: WRITE", query_id);
}

void instruccion_read(char* tabla, int pos, int size, uint32_t query_id) {
    // lógica de READ...
    log_info(logger, "## Query %d: - Instrucción realizada: READ", query_id);
}

void instruccion_tag(char* clave, char* valor, uint32_t query_id) {
    // lógica de TAG...
    log_info(logger, "## Query %d: - Instrucción realizada: TAG", query_id);
}

void instruccion_commit(char* tabla, uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: COMMIT", query_id);
}

void instruccion_flush(char* tabla, uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: FLUSH", query_id);
}

void instruccion_delete(char* tabla, uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: DELETE", query_id);
}

void instruccion_end(uint32_t query_id) {
    log_info(logger, "## Query %d: - Instrucción realizada: END", query_id);
}

bool parsear_file_tag(char* file_tag, char** nombre_archivo, char** nombre_etiqueta) {
    char* separador = strchr(file_tag, ':');
    if(separador == NULL) {
        return false;
    }
    
    // Extraer nombre del archivo
    int longitud_archivo = separador - file_tag;
    *nombre_archivo = malloc(longitud_archivo + 1);
    strncpy(*nombre_archivo, file_tag, longitud_archivo);
    (*nombre_archivo)[longitud_archivo] = '\0';
    
    // Extraer nombre de la etiqueta
    *nombre_etiqueta = strdup(separador + 1);
    
    return true;
}