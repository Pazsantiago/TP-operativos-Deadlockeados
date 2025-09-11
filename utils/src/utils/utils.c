#include <utils/utils.h>


t_log* iniciar_logger(char* path, char* name, bool is_active_console, t_log_level level) {

    t_log* nuevo_logger = log_create(path, name, is_active_console, level);

    if(nuevo_logger == NULL){
        fprintf(stderr, "[ERROR] iniciar_logger [%s]\n", path);
        exit(EXIT_FAILURE);
    }
        
    return nuevo_logger;
}

t_config* iniciar_config(char* path) {

    t_config* nuevo_config = config_create(path);

    if(nuevo_config == NULL){
        fprintf(stderr, "[ERROR] iniciar_config [%s]\n", path);
        exit(EXIT_FAILURE);
    }

    return nuevo_config;
}
int recibir_operacion(int socket_cliente)
{
	uint8_t cod_op;
	int bytes = recv(socket_cliente, &cod_op, sizeof(uint8_t), MSG_WAITALL);
	// //printf("\nEste es el opcode!!!!: %d\n", cod_op);
	if(bytes == 0) {		
		// //printf("SOCKET CERRADO POR EL CLIENTE\n");
		return 0;
	}if(bytes < 0) {		
		// //printf("ERROR AL RECIBIR LA OPERACION\n");		
		return -1;
	}
	// //printf("se recibio el codigo de operación: %d, con size de: %lu\n",cod_op,sizeof(uint8_t));
	return cod_op;

}

void error_exit(char *message) { 
    perror(message);
    exit(ERROR);
}
