#include <utils/utils.h>

void saludar(char* quien) {
    printf("Hola desde %s!!\n", quien);
}


// Funciones para Cliente
int crear_conexion_cliente(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;
	int err;
	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	err=getaddrinfo(ip, puerto, &hints, &server_info);
	if(err!=0){
		perror("Error en getaddrinfo");
		exit(EXIT_FAILURE);
	}
	// Ahora vamos a crear el socket.
	int socket_cliente = 0;
	socket_cliente = socket(server_info->ai_family,
		server_info->ai_socktype,
		server_info->ai_protocol);
	// Ahora que tenemos el socket, vamos a conectarlo
	err = connect(socket_cliente, server_info->ai_addr, server_info->ai_addrlen);
	if(err!=0){
		perror("Error en connect");
		exit(EXIT_FAILURE);
	}
	freeaddrinfo(server_info);

	return socket_cliente;
}

//Funciones para servidor

int iniciar_servidor(char* puerto, t_log* logger)//TO DO: fijarse si hay que meter una variable mensaje como argumento, para que el mensaje del log_trace cuando se inicia el servidor sea distinto.
{
	int socket_servidor;
	int err;
	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	err=getaddrinfo(NULL, puerto, &hints, &servinfo);
	if(err!=0){
		perror("Error en getaddrinfo");
		exit(EXIT_FAILURE);
	}
	// Creamos el socket de escucha del servidor
		socket_servidor = socket(servinfo->ai_family,
		servinfo->ai_socktype,
		servinfo->ai_protocol);
	// Asociamos el socket a un puerto(bind)
	err = setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
	if (err == -1) {
		perror("Error en setsockopt");
		exit(EXIT_FAILURE);
	}
	err = bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
	if(err!=0){
		perror("Error en bind");
		exit(EXIT_FAILURE);
	}
	// Escuchamos las conexiones entrantes(listen)
	err = listen(socket_servidor, SOMAXCONN);
	if(err!=0){
		perror("Error en listen");
		exit(EXIT_FAILURE);
	}
	freeaddrinfo(servinfo);
	log_trace(logger, "Listo para escuchar a mi cliente");//relacionado con el TO DO de arriba, que aca varie el mensaje.

	return socket_servidor;
}

int esperar_cliente(int socket_servidor, t_log* logger)
{
	// Aceptamos un nuevo cliente
	int socket_cliente;
	socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(logger, "Se conecto un cliente!");
	return socket_cliente;
}


void liberar_conexion(int socket)
{
	close(socket);
}

//cosas necesarias para mandar y recibir mensajes
typedef struct {
	uint32_t size;
	char* stream;
} t_buffer;
typedef struct {
	uint32_t codigo_operacion;
	t_buffer* buffer;
} t_paquete;

