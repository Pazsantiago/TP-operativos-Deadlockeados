#include "main.h"

t_config* config;
t_qc_config qc_config;
t_log* logger;
t_log* logger_de_comunicacion;
int conexion_master;

int main(int argc, char* argv[]) {
    
    printf("=== INICIANDO QUERY CONTROL ===\n");

    //iniciamos la config
    load_qc_config("qc.config");

    //iniciamos los loggers
    logger = iniciar_logger("qc.log", "QC", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("cq_debug.log", "QC", 1, LOG_LEVEL_DEBUG);

    //Query control intenta conectarse con Master
    conexion_master = conectarse_a_modulo("MASTER", qc_config.ip_master, qc_config.puerto_master, QC_CON_MASTER, logger_de_comunicacion);

    //ejemplo de recepcion de datos con deserializacion:

        // paquete_t* pack = recibir_paquete(conexion_master);

        // if (pack == NULL)
        // {
        //     perror("Error al recibir paquete de CPU");
        //     exit(EXIT_FAILURE);
        // }

        // switch (pack->cod_op)
        // {
        // case NUMERO:
        // {
        //     uint32_t numero;
        //     payload_read(pack->payload, &numero, sizeof(numero));
        //     log_info(logger,"El numero recibido por memoria es %d", numero);
        //     break;
        // }
        // case TEXTO:
        // {
        //     char* texto = payload_read_string(pack->payload);
        //     log_info(logger,"Texto recibido de memoria: %s", texto);
        //     break;
        // }
        
        // default:
        //     log_error(logger, "Operacion de memoria desconocida");
        //     break;
        // }

        // payload_destroy(pack->payload);
        // liberar_paquete(pack);


    liberar_qc();

    return 0;
}

void load_qc_config(char* path) {

    config = iniciar_config(path);

    if(config == NULL) {
        fprintf(stderr, "Config invalido!\n");
        exit(EXIT_FAILURE);
    }

    qc_config.ip_master = config_get_string_value(config,"IP_MASTER");
    qc_config.puerto_master = config_get_string_value(config,"PUERTO_MASTER");
    qc_config.log_level = config_get_string_value(config,"LOG_LEVEL");
}

void liberar_qc() {
    close(conexion_master);
    log_destroy(logger);
    log_destroy(logger_de_comunicacion);
    config_destroy(config);
}