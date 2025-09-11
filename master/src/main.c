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

    
    // MASTER espera que WORKER se conecte
    conexion_con_worker = esperar_conexion_de(WORKER_CON_MASTER, master_server);

    if(conexion_con_qc < 0) {
        log_error(logger_de_comunicacion, "MODULO WORKER NO PUDO CONECTARSE CON MASTER!");
        liberar_master();
        exit(EXIT_FAILURE);
    }
    
    log_debug(logger_de_comunicacion, "MODULO WORKER CONECTO CON MASTER EXITOSAMENTE!");
   
    // // MASTER espera que QUERY CONTROL se conecte
    // conexion_con_qc = esperar_conexion_de(QC_CON_MASTER, master_server);
    // if(conexion_con_qc < 0) {
    //     log_error(logger_de_comunicacion, "MODULO QUERY CONTROL NO PUDO CONECTARSE CON MASTER!");
    //     liberar_master();
    //     exit(EXIT_FAILURE);
    // }

    // log_debug(logger_de_comunicacion, "MODULO QUERY CONTROL CONECTO CON MASTER EXITOSAMENTE!");



    char* mensaje = "hola";
    int valor = 1;
    t_paquete* paquete = crear_paquete(MENSAJE, 0);
    agregar_a_paquete_uint32(paquete, &valor);
    enviar_paquete(paquete, conexion_con_worker);
    
    
    // Recibir codigo operación
    // Switch
    // t_buffer* buffer = buffer_create(0);
    // buffer -> stream = recibir_buffer(&size, cpu->cpu_fd);
    // path = buffer_read_string(buffer);
    // size = buffer_read_uint32(buffer);
    // buffer_destroy(buffer);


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