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

    load_worker_config("worker.config");

    logger = iniciar_logger("worker.log", "WORKER", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("worker_debug.log", "WORKER", 1, LOG_LEVEL_DEBUG);

    if(mkdir(worker_config.path_scripts, 0755) == -1 && errno != EEXIST) {
        fprintf(stderr, "Error al crear el directorio %s: %s\n", 
                worker_config.path_scripts, strerror(errno));
        exit(EXIT_FAILURE);
    }

    conexion_master = conectarse_a_modulo("MASTER", worker_config.ip_master, 
                                         worker_config.puerto_master, 
                                         WORKER_CON_MASTER, logger_de_comunicacion);

    conexion_storage = conectarse_a_modulo("STORAGE", worker_config.ip_storage, 
                                          worker_config.puerto_storage, 
                                          WORKER_CON_STORAGE, logger_de_comunicacion);
      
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

