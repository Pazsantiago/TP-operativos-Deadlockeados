#ifndef SERIALIZACION_H_
#define SERIALIZACION_H_

#include <utils/utils.h>


/***********************************************************************************/
/******************************* SERIALIZACION *************************************/
/***********************************************************************************/

void envio_simple(op_code codigo, void* datos, uint32_t size, int socket_destino);
void enviar_mensaje(char* mensaje, int socket_cliente);
int enviar_paquete(t_paquete* paquete, int socket_cliente);
void* serializar_paquete(t_paquete* paquete, uint32_t bytes);
void solicitar_memoria(char* nombre, uint32_t pid, int memoria_solicitada, int socket);
void enviar_fin_instruccion(int kernel_fd);

/***********************************************************************************/
/****************************** DESERIALIZACION ************************************/
/***********************************************************************************/

int recibir_operacion(int socket_cliente);
// t_paquete* recibir_paquete(int socket);
// t_list* crear_lista_paquete(void *stream, uint32_t size);
void* recibir_buffer(uint32_t* size, int socket_cliente);
char* recibir_mensaje(int socket_cliente);
int recibir_int(int socket);
uint32_t recibir_uint32_t(int socket);

t_paquete *crear_paquete(op_code code, uint32_t size);
t_buffer *buffer_create(uint32_t size);
void buffer_destroy(t_buffer *buffer);
void buffer_add(t_buffer *buffer, void *data, uint32_t size);
void buffer_read(t_buffer *buffer, void *data, uint32_t size);
bool buffer_read_bool(t_buffer *buffer);
uint64_t buffer_read_uint64(t_buffer *buffer);
void buffer_add_uint32(t_buffer *buffer, uint32_t data);
uint32_t buffer_read_uint32(t_buffer *buffer);
void buffer_add_uint8(t_buffer *buffer, uint8_t data);
uint8_t buffer_read_uint8(t_buffer *buffer);
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string);
char *buffer_read_string(t_buffer *buffer);
void agregar_a_paquete_uint64(t_paquete* paquete, void* valor);
void agregar_a_paquete_uint32(t_paquete* paquete, void* valor);
void agregar_a_paquete_int(t_paquete* paquete, void* valor);
void agregar_a_paquete_plus(t_paquete* paquete, void* valor, uint32_t tamanio);
void eliminar_paquete(t_paquete* paquete); 
#endif