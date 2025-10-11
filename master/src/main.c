#include "main.h"

t_config* config;
t_master_config master_config;
t_log* logger;
t_log* logger_de_comunicacion;
int master_server, conexion_con_qc, conexion_con_worker;
int contador_ids = 0;
t_list* qc_conectados;
t_list* workers_conectados;
t_list* lista_queries; // para tener registro completo 
t_queue* cola_ready;
t_queue* cola_exec;
pthread_t hilo_conexion;
pthread_t hilo_peticiones_qc;
pthread_t hilo_peticiones_worker;
pthread_t hilo_planificador;
pthread_mutex_t mutex_queries = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_ready = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_exec = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_workers = PTHREAD_MUTEX_INITIALIZER;

int main(int argc, char* argv[]) {
    
    printf("=== INICIANDO MASTER ===\n");
    
    //iniciamos la config
    load_master_config("master.config");

    //iniciamos los loggers
    logger = iniciar_logger("master.log", "MASTER", 1, LOG_LEVEL_INFO);
    logger_de_comunicacion = iniciar_logger("master_debug.log", "MASTER", 1, LOG_LEVEL_DEBUG);

    //inicializamos las listas de conexiones 
    qc_conectados = list_create();
    workers_conectados = list_create();
    lista_queries = list_create();

    //inicializamos colas
    cola_ready = queue_create();
    cola_exec = queue_create();
    
    //MASTER inicia un servidor que escucha por conexiones de Query Control y WORKER
    master_server = escuchar_conexiones_de("QUERY CONTROL y WORKER", master_config.puerto_escucha, logger_de_comunicacion);

    // MASTER inicia hilo aparte para la planificacion 
    pthread_create(&hilo_planificador, NULL, planificador_fifo, NULL);
    pthread_detach(hilo_planificador);

    // MASTER acepta conexiones y las distribuye según el handshake
    pthread_create(&hilo_conexion, NULL, aceptar_conexiones, NULL);

    // conexion_con_worker = esperar_conexion_de(WORKER_CON_MASTER, master_server);

    // if(conexion_con_qc < 0) {
    //     log_error(logger_de_comunicacion, "MODULO WORKER NO PUDO CONECTARSE CON MASTER!");
    //     liberar_master();
    //     exit(EXIT_FAILURE);
    // }

    // log_debug(logger_de_comunicacion, "MODULO WORKER CONECTO CON MASTER EXITOSAMENTE!");

    //EJEMPLO de envio de datos con serializacion:
    // int num = 7;
    // int tam_numero = sizeof(int);

    // char* string = "porfa que ande";
    // int tam_string = strlen(string) + sizeof(uint32_t) + 1;

    // payload_t *payload = payload_create(tam_string);

    // // payload_add(payload, &num, sizeof(int));
    // payload_add_string(payload, string);

    // paquete_t* pack = crear_paquete(TEXTO, payload);

    // if(enviar_paquete(conexion_con_qc, pack) != OK){
    //     printf("fallo al enviar el paquete a memoria");
    //     exit(EXIT_FAILURE);
    // }

    // payload_destroy(payload);
    // liberar_paquete(pack);
    //fin de ejemplo

    pthread_join(hilo_conexion, NULL);
    list_destroy_and_destroy_elements(qc_conectados, free);
    list_destroy_and_destroy_elements(workers_conectados, free);
    //liberar_master()
    return 0;
}

// server multihilo para atender las peticiones de los QC y workers

t_qc* crear_referencia_a_qc(int id, int socket){
    t_qc* nuevo_qc = malloc(sizeof(nuevo_qc)); 
    nuevo_qc->id = id;
    nuevo_qc->conexion_qc = socket;
    list_add(qc_conectados, nuevo_qc);
    return nuevo_qc;
}

t_worker* crear_referencia_a_worker(int id, int socket){
    t_worker* nuevo_worker = malloc(sizeof(nuevo_worker)); 
    nuevo_worker->id = id;
    nuevo_worker->conexion_worker = socket;
    nuevo_worker->estado = LIBRE;
    nuevo_worker->query_actual = -1;
    list_add(workers_conectados, nuevo_worker);
    return nuevo_worker;
}

void* atender_qc(void* s){
    int conexion_con_qc = *(int*)s;
    t_qc* qc_actual;
    while(1){
        paquete_t* pack = recibir_paquete(conexion_con_qc);

        if (pack == NULL)
        {
            perror("Error al recibir paquete de QUERY CONTROL");
            exit(EXIT_FAILURE);
        }

        switch (pack->cod_op)
        {
            case MANDAR_ID:
            {
                char* path_query = payload_read_string(pack->payload);
                int prioridad;
                payload_read(pack->payload, &prioridad, sizeof(int));

                pthread_mutex_lock(&mutex_queries);

                t_query* nueva_query = malloc(sizeof(t_query));
                nueva_quey->id = contador_ids++;
                nueva_query->path =strdup(path_query);
                nueva_query->prioridad = prioridad;
                nueva_query->estado = READY;
                nueva_query->socket_qc = conexion_con_qc;
                nueva_query->worker_asignado = -1;

                list_add(lista_queries, nueva_query);

                pthread_mutex_unlock(&mutex_queries);

                log_info(logger,"\n## Se conecta un Query Control para ejecutar la Query %s con prioridad %d - Id asignado:%d - Nivel multiprocesamiento: %d",
                        nueva_query->path,
                        nueva_query->prioridad,
                        nueva_query->id,
                        list_size(workers_conectados));

                pthread_mutex_lock(&mutex_ready);
                queue_push(cola_ready, nueva_query);
                pthread_mutex_unlock(&mutex_ready); //ver posible uso de monitores        

                break;         
               /* int id;
                payload_read(pack->payload, &id, sizeof(id));
                qc_actual = crear_referencia_a_qc(id, conexion_con_qc); 
                log_info(logger, "\nNuevo query control conectado: con id: %d", qc_actual->id);
                break;*/
            }
        }
        
        
        payload_destroy(pack->payload);
        liberar_paquete(pack);
    }
}

void* atender_worker(void* s){
    int conexion_con_worker = *(int*)s;
    t_worker* worker_actual;

    while(1){
        paquete_t* pack = recibir_paquete(conexion_con_worker);

        if (pack == NULL)
        {
            perror("Error al recibir paquete de QUERY CONTROL");
            exit(EXIT_FAILURE);
        }

        switch (pack->cod_op)
        {
            case MANDAR_ID:
            {
                int id;
                payload_read(pack->payload, &id, sizeof(id));
                worker_actual = crear_referencia_a_worker(id, conexion_con_worker); 
                log_info(logger, "\n## Se conecta el Worker %d - Cantidad total de Workers: %d",
                         worker_actual->id, 
                         list_size(workers_conectados));
                break;
            }
        }
        
        
        payload_destroy(pack->payload);
        liberar_paquete(pack);
    }
}

void* aceptar_conexiones(){
    while(1){
        // MASTER espera que QUERY CONTROL se conecte
        int conexion_con_modulo = accept(master_server, NULL, NULL);

        if(conexion_con_modulo < 0) {
            log_error(logger_de_comunicacion, "MODULO QUERY CONTROL O WORKER NO PUDO CONECTARSE CON MASTER!");
            liberar_master();
            exit(EXIT_FAILURE);
        }

        //mandamos el handshake para verificar
        conexion_t handshake = handshake_con_cliente(conexion_con_modulo);

        if (handshake != QC_CON_MASTER && handshake != WORKER_CON_MASTER) {
            perror("Error en handshake!");
            close(conexion_con_modulo);
            close(master_server);
            return ERROR;
        }

        switch (handshake)
        {
        case QC_CON_MASTER:
        log_debug(logger_de_comunicacion, "MODULO QUERY CONTROL CONECTO CON MASTER EXITOSAMENTE!");
            conexion_con_qc = conexion_con_modulo;
            pthread_create(&hilo_peticiones_qc, NULL, atender_qc, &conexion_con_qc);
            pthread_detach(hilo_peticiones_qc);
            break;
        
        case WORKER_CON_MASTER:
            log_debug(logger_de_comunicacion, "MODULO MASTER CONECTO CON MASTER EXITOSAMENTE!");
            conexion_con_worker = conexion_con_modulo;
            pthread_create(&hilo_peticiones_worker, NULL, atender_worker, &conexion_con_worker);
            pthread_detach(hilo_peticiones_worker);
            break;
        
        default:
            log_error(logger_de_comunicacion, "Handshake incorrecto! Tipo recibido: %d", handshake);
            log_error(logger_de_comunicacion, "Esperado: QC_CON_MASTER (%d) o WORKER_CON_MASTER (%d)", QC_CON_MASTER, WORKER_CON_MASTER);
            close(conexion_con_modulo);
            break;
        }
        }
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

void* planificador_fifo(){
    while(1){
        pthread_mutex_lock(&mutex_ready);
        pthread_mutex_lock(&mutex_workers);

        bool hay_queries_en_ready = !queue_is_empty(cola_ready);
        t_worker* worker_libre = buscar_worker_libre();

        // primero corrobora que hayan queries esperando y que alguno de los workers esté libre

        if(hay_queries_en_ready && worker_libre != NULL){
            t_query* q = queue_pop(cola_ready); // ya de por sí funciona con FIFO
            pthread_mutex_unlock(&mutex_ready);

            asignar_a_worker(q, worker_libre); // configuraciones correspondientes tanto en la query como en el worker (ej cambios de estados)

            
        } else {
            pthread_mutex_unlock(&mutex_ready);
            pthread_mutex_unlock(&mutex_workers);
        }

    }
}

t_worker* buscar_worker_libre(){
    for(int i = 0; i < list_size(workers_conectados); i++){
        t_worker* w = list_get(workers_conectados, i);
        if(w->estado == LIBRE) return w;
    }
    return NULL;
}

void asignar_a_worker(t_query* q, t_worker worker_libre){

    //Configuro la query
    q->estado = EXEC;
    q->worker_asignado = worker_libre->id;

    //Configuro el worker
    worker_libre->estado = OCUPADO;
    worker_libre->query_actual = q->id;

    pthread_mutex_lock(&mutex_exec);
    queue_push(cola_exec, q);
    pthread_mutex_unlock(&mutex_exec); //acá también ver tema de monitores

    enviar_query_a_worker(worker_libre, q); 

}

void enviar_query_a_worker(t_worker* worker, t_query* query){

    uint32_t tamaño = sizeof(int) + sizeof(int) + strlen(query->path) + 1 + sizeof(uint32_t);
    payload_t* payload = payload_create(size);

    payload_add(payload, &(query->id), sizeof(int));
    payload_add_string(payload, query->path);
    payload_add(payload, &(query->prioridad), sizeof(int));

    paquete_t* paquete = crear_paquete(MANDAR_QUERY, payload);

    enviar_paquete(worker->conexion_worker, paquete);

    payload_destroy(paquete->payload);
    liberar_paquete(paquete);

    log_info(logger, "\n## Se envia la Query %d (%d) al Worker %d",
            query->id,
            query->prioridad;
            worker->id);
}