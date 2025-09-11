#ifndef SERIALIZACION_H_
#define SERIALIZACION_H_

#include "utils.h"

typedef struct {
    uint32_t size; 
    uint32_t offset; 
    void* stream;    
} payload;

typedef struct {
	uint32_t cod_op;
	payload* payload;
} paquete;


payload *payload_create(uint32_t size);
paquete *crear_paquete(uint32_t operacion, payload *payloadCreado);
void payload_add(payload *payload, void *data, uint32_t size);
void payload_add_string(payload *payload, char* string);
void payload_read(payload *payload, void *data, uint32_t size);
char* payload_read_string(payload *payload);
int enviar_paquete(int socket, paquete *paquete);
paquete *recibir_paquete(int socket);
void payload_destroy(payload *payload);
void liberar_paquete(paquete *paquete);


#endif