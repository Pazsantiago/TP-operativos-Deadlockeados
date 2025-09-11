#include "main.h"

t_config* config;
t_worker_config worker_config;
t_log* logger;
t_log* logger_de_comunicacion;
int conexion_master, conexion_storage;

int main(int argc, char* argv[]) {
    
    printf("=== INICIANDO WORKER ===\n");

    //iniciamos la config
    load_worker_config("worker.config");

    //iniciamos los loggers
    logger = iniciar_logger("worker.log", "WORKER", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("worker_debug.log", "WORKER", 1, LOG_LEVEL_DEBUG);

    //WORKER intenta conectarse con MASTER
    conexion_master = conectarse_a_modulo("MASTER", worker_config.ip_master, worker_config.puerto_master, WORKER_CON_MASTER, logger_de_comunicacion);

    //WORKER intenta conectarse con STORAGE
    conexion_storage = conectarse_a_modulo("STORAGE", worker_config.ip_storage, worker_config.puerto_storage, WORKER_CON_STORAGE, logger_de_comunicacion);

    uint32_t size = 0;
    int cod_op = recibir_operacion(conexion_master);
    t_buffer* buffer = buffer_create(0);
    buffer -> stream = recibir_buffer(&size, conexion_master);
    uint32_t path = buffer_read_uint32(buffer);
    buffer_destroy(buffer);
    printf("\nEl path es de: %d", path);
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
