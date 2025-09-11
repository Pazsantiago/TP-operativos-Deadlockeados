#include <utils/serializacion.h>

/***********************************************************************************/
/******************************* SERIALIZACION *************************************/
/***********************************************************************************/
//FUNCION PARA ENVIAR DATOS SIMPLES GENERICAMENTE
void envio_simple(op_code codigo, void* datos, uint32_t size, int socket_destino) {
    t_paquete* paquete = crear_paquete(codigo,size);	
    buffer_add(paquete->buffer, datos, size);
    if (enviar_paquete(paquete, socket_destino)==-1){
		//printf("Fallo al enviar la operación: envío_simple \n");
	}
}
//Recibe el mensaje y el socket, empaqueta el mensaje, lo serializa y envía por socket
void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = crear_paquete(MENSAJE,strlen(mensaje) + 1);	
	buffer_add(paquete->buffer,mensaje,paquete->buffer->size);
	if (enviar_paquete(paquete,socket_cliente)==-1){
		//printf("Fallo al enviar la operación: enviar_mensaje \n");
	}
}

//SE ENVIA AL MODULO IO EL PID DEL PROCESO QUE LO VA A OCUPAR Y POR CUANTO TIEMPO

//calcula los bytes del paquete, lo serializa y lo envía con el socket
int enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	uint32_t bytes = paquete->buffer->size + sizeof(uint8_t) + sizeof(uint32_t);
	void* a_enviar = serializar_paquete(paquete, bytes);
	//printf("Estas enviando: %d bytes\n",bytes);
	int resultado = send(socket_cliente, a_enviar, bytes, 0);
	if (resultado == -1){
		free(a_enviar);
		eliminar_paquete(paquete);
		return resultado;
	}
	free(a_enviar);
	eliminar_paquete(paquete);
	return 1;
}
//EMPAQUETA EL BUFFER CON EL CODIGO DE OPERACION Y DEVUELVE EL PAQUETE EN UN PUNTERO
void* serializar_paquete(t_paquete* paquete, uint32_t bytes)
{
	void * a_enviar = malloc(bytes);
	int desplazamiento = 0;
	memcpy(a_enviar + desplazamiento, &(paquete->codigo_operacion), sizeof(uint8_t));
	desplazamiento+= sizeof(uint8_t);
	memcpy(a_enviar + desplazamiento, &(paquete->buffer->size), sizeof(uint32_t));
	desplazamiento+= sizeof(uint32_t);
	memcpy(a_enviar + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	return a_enviar;
}
//ENVIAR SOLICITUD DE MEMORIA
void solicitar_memoria(char* nombre, uint32_t pid, int memoria_solicitada, int socket){
	//printf("SOLICITANDO ESPACIO A MEMORIA...\n");	
	t_paquete* paquete = crear_paquete(INIC_PROC, 0);
	agregar_a_paquete_uint32(paquete, &pid);
	agregar_a_paquete_plus(paquete, nombre, strlen(nombre)+1);
	printf("\n\nNOMBRE DEL PROCESO:%s, pid: %d\n\n",nombre,pid);
	agregar_a_paquete_uint32(paquete, &memoria_solicitada);	
	enviar_paquete(paquete, socket);
	
	//printf("solicitaste espacio a memoria con el pid:%d", pid);
}


void agregar_a_paquete_uint64(t_paquete* paquete, void* valor) {
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint64_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, valor, sizeof(uint64_t));
    paquete->buffer->size += sizeof(uint64_t);
}

void agregar_a_paquete_uint32(t_paquete* paquete, void* valor) {
    paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(uint32_t));
    memcpy(paquete->buffer->stream + paquete->buffer->size, valor, sizeof(uint32_t));
    paquete->buffer->size += sizeof(uint32_t);
}

void agregar_a_paquete_int(t_paquete* paquete, void* valor)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + sizeof(int));
	
	memcpy(paquete->buffer->stream + paquete->buffer->size, valor, sizeof(int));

	paquete->buffer->size += sizeof(int);
}

void agregar_a_paquete_plus(t_paquete* paquete, void* valor, uint32_t tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(uint32_t));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(uint32_t));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(uint32_t), valor, tamanio);

	paquete->buffer->size += tamanio + sizeof(uint32_t);
}

void eliminar_paquete(t_paquete* paquete)
{
	if (paquete==NULL)
	{
		printf("Estas intentando eliminar un paquete NULL");
	}
	
	if (paquete->buffer == NULL)
	{
		printf("Estas intentando eliminar un buffer NULL");
		free(paquete);
	}
	
	if (paquete->buffer->stream==NULL){
		printf("Estas intentando eliminar un stream NULL");
		free(paquete->buffer);
		free(paquete);
	}
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void enviar_fin_instruccion(int kernel_fd){
	t_paquete* paquete = crear_paquete(FIN_IO, NULL); 
	enviar_paquete(paquete, kernel_fd);
	eliminar_paquete(paquete);
}

/***********************************************************************************/
/****************************** DESERIALIZACION ************************************/
/***********************************************************************************/

// RECIBE EL PROCESO Y EL TIEMPO A ATENDER Y DEVUELVE LOS DATOS DEL PROCESO PARA QUE LOS ATIENDA EL KERNEL

/*
t_paquete* recibir_paquete(int socket){
	uint8_t cod_op = recibir_operacion(socket);
	uint32_t size = 0;
	void *buffer = recibir_buffer(&size,socket);
    t_paquete* paquete = crear_paquete(cod_op,size);
	paquete->buffer = buffer;
    return paquete;
}*/
//GENERA UNA LISTA CON EL CONTENIDO DEL BUFFER DEL PAQUETE
/*t_list* crear_lista_paquete(void *stream, uint32_t size){	
	int desplazamiento = 0;		
	if (stream == NULL) return NULL;
	t_list* valores = list_create();
	uint32_t tamanio;
	while(desplazamiento < size){
		if (desplazamiento + sizeof(uint32_t) > size) {
    		//printf("Tamaño inválido al recibir paquete (etapa tamanio).");
    		break;
		}		
		memcpy(&tamanio, stream + desplazamiento, sizeof(uint32_t));	
		desplazamiento += sizeof(uint32_t);
		if (desplazamiento+tamanio > size){
			//printf("Tamaño inválido al recibir paquete (etapa tamanio).");
    		break;
		}
		void* valor = malloc(tamanio);
		memcpy(valor, stream+desplazamiento, tamanio);		
		desplazamiento+=tamanio;
		list_add(valores, valor);
	}
	free(stream);
	return valores;
}*/
//RECIBE EL BUFFER, UN SIZE VACIO Y DEVUELVE UN PUNTERO AL CONTENIDO DEL STREAM
void* recibir_buffer(uint32_t* size, int socket_cliente)
{		
	if (recv(socket_cliente, size, sizeof(uint32_t), MSG_WAITALL)==-1){
		error_show("No se pudo recibir el size del buffer\n");
		return NULL;
	}	
	if (*size == 0){
		//printf("\n\nEstas recibiendo un size de: %d\n\n",*size);
		return NULL;
	}	
	void * stream= malloc(*size);
	if (!stream) {
        error_show("Falló el malloc del buffer\n");
        return NULL;
    }
	if (recv(socket_cliente, stream, *size, MSG_WAITALL) <= 0){
        error_show("No se pudo recibir el stream del buffer\n");
        free(stream);
        return NULL;
    }
	////printf("recibiste: %lu bytes\n",sizeof(uint32_t) + *size);
	return stream;
}
// Utilizo la funcion recibir_buffer para que me devuelva el mensaje
char* recibir_mensaje(int socket_cliente)
{
	uint32_t size;
	void* stream = recibir_buffer(&size, socket_cliente);
	char* mensaje = malloc(size + 1);
	if (!mensaje) {
		free(stream);
		error_show("Falló malloc en recibir_mensaje\n");
		close(socket_cliente);
		return NULL;
	}
	memcpy(mensaje, stream, size);
	mensaje[size] = '\0';
	free(stream);
    return mensaje;	
}
int recibir_int(int socket){
	uint32_t size;
	int *stream = recibir_buffer(&size, socket);
	if (!stream) return -1;
	int valor = *stream;
	free(stream);
    return valor;	
}
uint32_t recibir_uint32_t(int socket){
	uint32_t size;
	int *stream = recibir_buffer(&size, socket);
	if (!stream) return -1;
	uint32_t valor = *stream;
	free(stream);
    return valor;	
}

// Algunas primitivas de serialización que podrían ser útiles //

t_paquete *crear_paquete(op_code code, uint32_t size){
	t_paquete* paquete = malloc(sizeof(t_paquete));
	if (paquete == NULL)
	{
		//printf("Error al alocar memoria para el paquete");
		return NULL;
	}	
	paquete->codigo_operacion = code;
	paquete->buffer = buffer_create(size);
	if (paquete->buffer == NULL) {
    	//printf("Error al crear el buffer\n");
    	eliminar_paquete(paquete);
    return NULL;
	}
	return paquete;
}

// Crea un buffer vacío de tamaño size y offset 0
t_buffer *buffer_create(uint32_t size){
	t_buffer* buffer = malloc(sizeof(t_buffer));
	buffer->size = size;
	buffer->offset = 0;
	buffer->stream = malloc(size);
	return buffer;
}
// Libera la memoria asociada al buffer
void buffer_destroy(t_buffer *buffer){
	free(buffer->stream); // Es el unico puntero
	free(buffer);
}
// Agrega un stream al buffer en la posición actual y avanza el offset
void buffer_add(t_buffer *buffer, void *data, uint32_t size){
	memcpy(buffer->stream+buffer->offset,data,size);
	buffer->offset += size;
}
// Guarda size bytes del principio del buffer en la dirección data y avanza el offset
void buffer_read(t_buffer *buffer, void *data, uint32_t size){
	memcpy(data,buffer->stream+buffer->offset,size);
	buffer->offset += size;
}
// más abstracción
// Agrega un uint32_t al buffer
void buffer_add_uint32(t_buffer *buffer, uint32_t data){
	buffer_add(buffer,&data,sizeof(uint32_t));
}
// Lee un bool del buffer y avanza el offset
bool buffer_read_bool(t_buffer *buffer){
	bool data=0;
	buffer_read(buffer,&data,sizeof(bool));	
	return data;
}
// Lee un uint64_t del buffer y avanza el offset
uint64_t buffer_read_uint64(t_buffer *buffer){
	uint64_t data=0;
	buffer_read(buffer,&data,sizeof(uint64_t));	
	return data;
}
// Lee un uint32_t del buffer y avanza el offset
uint32_t buffer_read_uint32(t_buffer *buffer){
	uint32_t data=0;
	buffer_read(buffer,&data,sizeof(uint32_t));	
	return data;
}
// Agrega un uint8_t al buffer
void buffer_add_uint8(t_buffer *buffer, uint8_t data){
	buffer_add(buffer,&data,sizeof(uint8_t));
}
// Lee un uint8_t del buffer y avanza el offset
uint8_t buffer_read_uint8(t_buffer *buffer){
	uint8_t data=0;
	buffer_read(buffer,&data,sizeof(uint8_t));	
	return data;
}
// Agrega string al buffer con un uint32_t adelante indicando su longitud
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string){
	buffer_add_uint32(buffer,length);
	buffer_add(buffer,string,length);
	buffer->offset+=length;
}
// Lee un string y su longitud del buffer y avanza el offset
char *buffer_read_string(t_buffer *buffer){
	uint32_t length = buffer_read_uint32(buffer);
	char* string = malloc(length);
	memcpy(string, buffer->stream + buffer->offset, length);
	buffer->offset += length;
	return string;
}
