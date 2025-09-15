#include "main.h"

t_config* config;
t_storage_config storage_config;
t_log* logger;
t_log* logger_de_comunicacion;
int storage_server, conexion_con_worker;
t_list* workers_conectados;
pthread_t hilo_conexion_workers;
pthread_t hilo_peticiones_worker;


t_worker* crear_referencia_a_worker(int id, int socket){
    t_worker* nuevoWorker = malloc(sizeof(nuevoWorker)); 
    nuevoWorker->id = id;
    nuevoWorker->conexion_worker = socket;
    list_add(workers_conectados, nuevoWorker);
    return nuevoWorker;
}


void* atender_workers(void* s){
    int conexion_con_worker = *(int*)s;
    t_worker* worker_actual;
    while(1){
        paquete_t* pack = recibir_paquete(conexion_con_worker);

        if (pack == NULL)
        {
            perror("Error al recibir paquete de WORKER");
            exit(EXIT_FAILURE);
        }

        switch (pack->cod_op)
        {
            case MANDAR_ID:
            {
                int id;
                payload_read(pack->payload, &id, sizeof(id));
                worker_actual = crear_referencia_a_worker(id, conexion_con_worker); 
                log_info(logger, "\nNuevo worker conectado: con id: %d", worker_actual->id);
                break;
            }
        }
        
        
        payload_destroy(pack->payload);
        liberar_paquete(pack);
    }
}


void* aceptar_conexiones_con_worker(){
    while(1){
        // Storage espera que WORKER se conecte
        conexion_con_worker = esperar_conexion_de(WORKER_CON_STORAGE, storage_server);

        if(conexion_con_worker < 0) {
            log_error(logger_de_comunicacion, "MODULO WORKER NO PUDO CONECTARSE CON STORAGE!");
            liberar_storage();
            exit(EXIT_FAILURE);
        }
        log_debug(logger_de_comunicacion, "MODULO WORKER CONECTO CON STORAGE EXITOSAMENTE!");       
        
        //Hilo que se va creando a medida que viene un worker y atiende sus peticiones
        pthread_create(&hilo_peticiones_worker, NULL, atender_workers, &conexion_con_worker);
        pthread_detach(hilo_peticiones_worker);
    }
} 

void fs_init(){
    if(strcmp(storage_config.fresh_start, "TRUE") == 0){
        printf("El valor es fresh start");
    }else{
        printf("El valor NO es fresh start"); 
    }
}
 

int main(int argc, char* argv[]) {
    
    printf("=== INICIANDO STORAGE ===\n"); 

    //iniciamos variables
    workers_conectados = list_create();
    
    //iniciamos la config
    load_storage_config("storage.config");

    //iniciamos los loggers
    logger = iniciar_logger("master.log", "MASTER", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("master_debug.log", "MASTER", 1, LOG_LEVEL_DEBUG);
    
    //Storage inicia un servidor que escucha conexiones de WORKER
    storage_server = escuchar_conexiones_de("QUERY CONTROL y WORKER", storage_config.puerto_escucha, logger_de_comunicacion);

    //Hilo que queda esperando a que se vayan conectando concurrentemente los worker
    
    pthread_create(&hilo_conexion_workers, NULL, aceptar_conexiones_con_worker, NULL);
    
    //Se inicia el filesystem
    // char* bitmap_path = ;
    // char* superblock_path = ;
    // char* blocks_path = ;

    //fs_init();

    //Se libera memoria final
    pthread_join(hilo_conexion_workers, NULL);
    list_destroy_and_destroy_elements(workers_conectados, free);
    //liberar_storage()
    return 0;
}

void load_storage_config(char* path) {

    config = iniciar_config(path);

    if(config == NULL) {
        fprintf(stderr, "Config invalido!\n");
        exit(EXIT_FAILURE);
    }

    storage_config.puerto_escucha = config_get_string_value(config,"PUERTO_ESCUCHA");
    storage_config.fresh_start = config_get_string_value(config,"FRESH_START");
    storage_config.punto_montaje = config_get_string_value(config,"PUNTO_MONTAJE");
    storage_config.retardo_operacion = config_get_int_value(config,"RETARDO_OPERACION");
    storage_config.retardo_acceso_bloque = config_get_int_value(config,"RETARDO_ACCESO_BLOQUE");
    storage_config.log_level = config_get_string_value(config,"LOG_LEVEL");
}

void liberar_storage() {
    close(storage_server);
    close(conexion_con_worker);
    log_destroy(logger);
    log_destroy(logger_de_comunicacion);
    config_destroy(config);
}