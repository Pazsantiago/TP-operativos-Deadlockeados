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

#include <readline/readline.h>
#include <assert.h>
#include <pthread.h> // pthread_create()

#define ERROR -1
#define OK     0

typedef char* String;

typedef enum {

    NADA, // LO PUSE PORQUE CUANDO HACEMOS RECIBIR OPERACION Y EL SOCKET ESTA CERRADO DA 0, PARA QUE NO SE CONFUNDA CON UN OP_CODE VALIDO
	MENSAJE, // 1
    MENSAJE_KERNEL, //2
    EJECUTAR_IO, //3
	LIBERAR_IO, //4
    IO_SLEEP, //5
    NOMBRE_IO, //6
    FIN_IO, //7
    CREAR_PROCESO_STATUS, //8
    MEM_STATUS, //9
    PAQUETE, //10
    INIC_PROC, //11
    PEDIR_INSTRUCCION, //12
    INSTRUCCION, //13
    PEDIR_MEMORIA, //14
    LIBERAR_MEMORIA, //15 NO SE USA MAS
    SUSPENDER_PROCESO, //16
    HANDSHAKE_CPU_KERNEL, //17 - CPU le manda a kernel el id de ese cpu
    PID_PC, //18 - PID y PC a CPU, probablemente se puede implementar de otra forma
    PROXIMA_INSTRUCCION, //19 - CPU solicita la proxima instruccion a memoria
    LECTURA, // 20 -
    ESCRITURA, // 21 -
    RESPUESTA_LECTURA,// 22 -
    RESPUESTA_INSTRUCCION,//23 - memoria le manda la instruccion a cpu
    SYSCALL_IO, //24 - syscall que manda cpu a kernel
    SYSCALL_INIT_PROC, //25 - syscall que manda cpu a kernel
    SYSCALL_DUMP_MEMORY, //26 - syscall que manda cpu a kernel
    SYSCALL_EXIT, //27 - syscall que manda cpu a kernel
    DESALOJO_CPU, //28 - cpu le manda a kernel que desalojo
    INTERRUPCION_CPU, //29 -
    CANTIDAD_CODIGOS, // 30 -
    CONFIG_MEMORIA_CPU, //31 - memoria le manda el tamanio de paginas y las entradas por tabla a cpu
    RESPUESTA_CONFIG_MEMORIA_CPU, // 32 -
    OBTENER_MARCO_MEMORIA, //33 - CPU le manda a memoria el pid(no se si es necesario) y todas las entradas de los niveles de la tabla de páginas
    RESPUESTA_MARCO, // 34 -
    LEER_MEMORIA, // 35 -CPU le manda a memoria una direccion y tamanio para leer con su pid    
    ESCRIBIR_MEMORIA, //36 - CPU le manda a memoria un pid, direccion y datos(string) para escribir 
    RESPUESTA_ESCRITURA, //37 - memoria le responde a cpu la escritura de memoria
    ESCRIBIR_DE_CACHE_MEMORIA, //38 - CPU manda lo de cache para actualizar la memoria
    RESPUESTA_ESCRITURA_CACHE, //39 - memoria le responde a cpu una confirmacion de la escritura que vino de cache
    LEER_DE_CACHE_MEMORIA, //40 - CPU pide lo de memoria para actualizar la cache
    RESPUESTA_LECTURA_CACHE, //41 - memoria le mande a cpu lo que pidio la cache
    DESUSPENDER_PROCESO,   // 42 - 
    FINALIZAR_PROCESO,     // 43 -
    LEER_PAGINA_COMPLETA,   // 44 -
    ACTUALIZAR_PAGINA_COMPLETA, //45-
    RESPUESTA_LEER_PAGINA, // 46-
    RESPUESTA_OK, //47- ENVIAR REPUESTA A CPU KERNEL
    PEDIR_PC_CPU, // 48
    RESPUESTA_DESUSPENDER_PROCESO, //49 - 
    DUMP_MEMORY_OK,
    SOLICITUD_DUMP_MEMORY //51
} op_code;

typedef struct {
	uint32_t size;
	uint32_t offset;
	void* stream;
} t_buffer;

typedef struct {
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;

typedef enum {
    QC_CON_MASTER = 0,
    WORKER_CON_MASTER,
    WORKER_CON_STORAGE,
    HANDSHAKE_ERROR
} conexion_t; // Tipo de conexión especifico entre modulos


t_log* iniciar_logger(char* path, char* name, bool is_active_console, t_log_level level);
int recibir_operacion(int socket_cliente);
t_config* iniciar_config(char* path);
void error_exit(char *message);
#endif

