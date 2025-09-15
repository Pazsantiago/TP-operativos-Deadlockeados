#include "main.h"

t_config* config;
t_master_config master_config;
t_log* logger;
t_log* logger_de_comunicacion;
int master_server, conexion_con_qc, conexion_con_worker;


int main(int argc, char* argv[]) {
    
    printf("=== INICIANDO MASTER ===\n");
    
    //iniciamos la config
    load_master_config("master.config");

    //iniciamos los loggers
    logger = iniciar_logger("master.log", "MASTER", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("master_debug.log", "MASTER", 1, LOG_LEVEL_DEBUG);
    
    //MASTER inicia un servidor que escucha por conexiones de Query Control y WORKER
    master_server = escuchar_conexiones_de("QUERY CONTROL y WORKER", master_config.puerto_escucha, logger_de_comunicacion);

    // MASTER espera que QUERY CONTROL se conecte
    conexion_con_qc = esperar_conexion_de(QC_CON_MASTER, master_server);

    if(conexion_con_qc < 0) {
        log_error(logger_de_comunicacion, "MODULO QUERY CONTROL NO PUDO CONECTARSE CON MASTER!");
        liberar_master();
        exit(EXIT_FAILURE);
    }

    log_debug(logger_de_comunicacion, "MODULO QUERY CONTROL CONECTO CON MASTER EXITOSAMENTE!");

    // MASTER espera que WORKER se conecte
    // conexion_con_worker = esperar_conexion_de(WORKER_CON_MASTER, master_server);

    // if(conexion_con_qc < 0) {
    //     log_error(logger_de_comunicacion, "MODULO WORKER NO PUDO CONECTARSE CON MASTER!");
    //     liberar_master();
    //     exit(EXIT_FAILURE);
    // }

    // log_debug(logger_de_comunicacion, "MODULO WORKER CONECTO CON MASTER EXITOSAMENTE!");

    //EJEMPLO de envio de datos con serializacion:
    int num = 7;
    int tam_numero = sizeof(int);

    char* string = "porfa que ande";
    int tam_string = strlen(string) + sizeof(uint32_t) + 1;

    payload_t *payload = payload_create(tam_string);

    // payload_add(payload, &num, sizeof(int));
    payload_add_string(payload, string);

    paquete_t* pack = crear_paquete(TEXTO, payload);

    if(enviar_paquete(conexion_con_qc, pack) != OK){
        printf("fallo al enviar el paquete a memoria");
        exit(EXIT_FAILURE);
    }

    payload_destroy(payload);
    liberar_paquete(pack);
    //fin de ejemplo


    //liberar_master()
    return 0;
}

void load_master_config(char* path) {

    config = iniciar_config(path);

    if(config == NULL) {
        fprintf(stderr, "Config invalido!\n");
        exit(EXIT_FAILURE);
    }

    master_config.puerto_escucha = config_get_string_value(config,"PUERTO_ESCUCHA");
    master_config.algoritmo_planificacion = config_get_string_value(config,"ALGORITMO_PLANIFICACION");
    master_config.tiempo_aging = config_get_int_value(config,"TIEMPO_AGING");
    master_config.log_level = config_get_string_value(config,"LOG_LEVEL");
}

void liberar_master() {
    close(master_server);
    close(conexion_con_qc);
    log_destroy(logger);
    log_destroy(logger_de_comunicacion);
    config_destroy(config);
}