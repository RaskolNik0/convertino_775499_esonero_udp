/*
 * main.c
 *
 * UDP Client - Template for Computer Networks assignment
 *
 * This file contains the boilerplate code for a UDP client
 * portable across Windows, Linux, and macOS.
 */

#if defined WIN32
#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <ctype.h>
#include "protocol.h"

void clearwinsock() {
#if defined WIN32
	WSACleanup();
#endif
}

int main(int argc, char *argv[]) {

	// TODO: Implement client logic

	#if defined WIN32
		SetConsoleOutputCP(65001);
	#endif

	weather_request_t request;
	weather_response_t res;

	memset(&request, 0, sizeof(request));

	char* richiesta = NULL;
	char* server_ip = "localhost";
	int server_port = SERVER_PORT;

	for(int i=1; i<argc; i++){
		if(strcmp(argv[i], "-r") == 0 && i+1 < argc){
			richiesta = argv[++i];
		}else if(strcmp(argv[i], "-s") == 0 && i+1 < argc){
			server_ip = argv[++i];
		}else if(strcmp(argv[i], "-p") == 0 && i+1 < argc){
			server_port = atoi(argv[++i]);
		}
	}

	if(richiesta == NULL){
		printf("Argomenti da riga di comando non validi\n");
		printf("Uso corretto: -r ""<type>"" ""<city>"" \n");
		return -1;
	}

	size_t max_lenght = (sizeof(request.city) - 1) + 2;

	if(strlen(richiesta) > max_lenght){
		printf("Stringa troppo lunga\n");
		return -1;
	}

	request.type = richiesta[0];
	strncpy(request.city, richiesta + 2, sizeof(request.city) - 1);
	request.city[63] = '\0';

#if defined WIN32
	// Initialize Winsock
	WSADATA wsa_data;
	int result = WSAStartup(MAKEWORD(2,2), &wsa_data);
	if (result != NO_ERROR) {
		printf("Error at WSAStartup()\n");
		return 0;
	}
#endif

	int my_socket;

	// TODO: Create UDP socket

	my_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

	if(my_socket < 0){
		printf("socket creation failed.\n");
		return -1;
	}

	// TODO: Configure server address

	//Forward lookup

	struct hostent *host;

	if((host = gethostbyname(server_ip)) == NULL){
		printf("gethostbyname() failed.\n");
		closesocket(my_socket);
		clearwinsock();
		return -1;
	}

	struct sockaddr_in server_addr;
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(server_port);
	server_addr.sin_addr = *((struct in_addr *)host->h_addr);

	// TODO: Implement UDP communication logic

	// serializza type e city + sendto

	char buffer[sizeof(request.type) + sizeof(request.city)];
	int offset = 0;

	memcpy(buffer + offset, &request.type, sizeof(request.type));
	offset += sizeof(request.type);

	memcpy(buffer + offset, &request.city, sizeof(request.city));
	offset += sizeof(request.city);

	if(sendto(my_socket, buffer, offset, 0, (struct sockaddr*)&server_addr, sizeof(server_addr))< 0){
		printf("sendto() failed.\n");
		closesocket(my_socket);
		clearwinsock();
		return -1;
	}

	// recvfrom + deserializza status, type e value

	char recvBuffer[sizeof(uint32_t) + sizeof(char) + sizeof(float)];
	int recv_offset = 0;

	socklen_t server_len = sizeof(server_addr);

	if(recvfrom(my_socket, recvBuffer, sizeof(recvBuffer), 0, (struct sockaddr*)&server_addr, &server_len)< 0){
		printf("recvfrom() failed.\n");
		closesocket(my_socket);
		clearwinsock();
		return -1;
	}

	uint32_t net_status;
	memcpy(&net_status, recvBuffer + recv_offset, sizeof(uint32_t));
	res.status = ntohl(net_status);
	recv_offset += sizeof(uint32_t);

	memcpy(&res.type, recvBuffer + recv_offset, sizeof(char));
	recv_offset += sizeof(char);

	uint32_t net_value;
	memcpy(&net_value, recvBuffer + recv_offset, sizeof(uint32_t));
	net_value = ntohl(net_value);
	memcpy(&res.value, &net_value, sizeof(float));

	// Reverse lookup

	char host_name[NI_MAXHOST];
	char host_ip[INET_ADDRSTRLEN];

	inet_ntop(AF_INET, &(server_addr.sin_addr), host_ip, INET_ADDRSTRLEN);

	if(getnameinfo((struct sockaddr*)&server_addr, server_len, host_name, NI_MAXHOST, NULL, 0, 0) != 0){
		strcpy(host_name, host_ip);
	}

	formatta_citta(request.city);

	//controllo sullo status della risposta

	switch(res.status){
		case 0 :
			switch(res.type){
				case 't' :
					printf("Ricevuto risultato dal server %s (ip %s). %s: Temperatura = %.1f°C", host_name, host_ip, request.city, res.value);
					break;
				case 'h' :
					printf("Ricevuto risultato dal server %s (ip %s). %s: Umidità = %.1f%%", host_name, host_ip, request.city, res.value);
					break;
				case 'w' :
					printf("Ricevuto risultato dal server %s (ip %s). %s: Vento = %.1f km/h", host_name, host_ip, request.city, res.value);
					break;
				case 'p' :
					printf("Ricevuto risultato dal server %s (ip %s). %s: Pressione = %.1f hPa", host_name, host_ip, request.city, res.value);
					break;
			}
			break;
		case 1 :
			printf("Ricevuto risultato dal server %s (ip %s). Città non disponibile\n", host_name, host_ip);
			break;
		case 2 :
			printf("Ricevuto risultato dal server %s (ip %s). Richiesta non valida\n", host_name, host_ip);
			break;
	}

	// TODO: Close socket

	closesocket(my_socket);

	clearwinsock();
	return 0;
} // main end

void formatta_citta(char * str){

	//stringa in lowercase

	for(int i=0; str[i] != '\0'; i++){
		str[i] = tolower(str[i]);
	}

	//primo carattere in uppercase

	str[0] = toupper(str[0]);
}
