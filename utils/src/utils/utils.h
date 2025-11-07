#ifndef UTILS_H_
#define UTILS_H_

#include <stdio.h> // printf()
#include <stdlib.h> // exit()
#include <string.h> // memset()
#include <unistd.h> // fork(), close()
#include <stdint.h>

#include <sys/socket.h> // socket(), accept(), connect()
#include <sys/types.h> // socket(), accept(), connect()
#include <netdb.h> // getaddrinfo()

#include <commons/config.h>
#include <commons/log.h>
#include <commons/string.h>
#include <commons/collections/list.h>
#include <commons/collections/dictionary.h>
#include <commons/temporal.h>
#include <commons/collections/queue.h>

#include <readline/readline.h>
#include <assert.h>
#include <pthread.h> // pthread_create()

#define ERROR -1
#define OK     0

typedef char* String;

typedef enum {
    QC_CON_MASTER = 0,
    WORKER_CON_MASTER,
    WORKER_CON_STORAGE,
    HANDSHAKE_ERROR
} conexion_t; // Tipo de conexión especifico entre modulos

typedef enum {
    NUMERO = 1,
    TEXTO,
    MANDAR_ID,
    MANDAR_QUERY,
    DESALOJAR_QUERY,
    DEVOLVER_PC,
    REANUDAR_QUERY,
    FINALIZAR_QUERY_CON_ERROR,
    RESULTADO_LECTURA
} tipo_op;




t_log* iniciar_logger(char* path, char* name, bool is_active_console, t_log_level level);
t_config* iniciar_config(char* path);
void error_exit(char *message);

#endif

