/*
 * main.c
 *
 * UDP Server - Template for Computer Networks assignment
 *
 * This file contains the boilerplate code for a UDP server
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
#include <time.h>
#include "protocol.h"

void clearwinsock() {
#if defined WIN32
	WSACleanup();
#endif
}

int main(int argc, char *argv[]) {

	// TODO: Implement server logic

	srand(time(NULL));

	weather_request_t req;
	weather_response_t response;

	const char* citta_ammesse[NUM_CITTA] = {"bari", "roma", "milano", "napoli", "torino", "palermo", "genova", "bologna", "firenze", "venezia"};

	int port = SERVER_PORT;

	for(int i=1; i<argc; i++){
		if(strcmp(argv[i], "-p") == 0 && i+1 < argc){
			port = atoi(argv[++i]);
		}
	}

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
	
	struct sockaddr_in server_addr;
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(port);
	server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

	// TODO: Bind socket

	if(bind(my_socket, (struct sockaddr*) &server_addr, sizeof(server_addr)) < 0){
		printf("bind() failed.\n");
		closesocket(my_socket);
		clearwinsock();
		return -1;
	}

	// TODO: Implement UDP datagram reception loop 

	char recvBuffer[BUFFER_SIZE];
	struct sockaddr_in client_address;

	while(1){

		socklen_t client_len = sizeof(client_address);
		int offset = 0;
		int flag = 0;

		if(recvfrom(my_socket, recvBuffer, BUFFER_SIZE, 0, (struct sockaddr*)&client_address, &client_len) < 0){
			printf("recvfrom() failed.\n");
			continue;
		}

		//Deserializza type e city

		memcpy(&req.type, recvBuffer + offset, sizeof(req.type));
		offset += sizeof(req.type);

		memcpy(&req.city, recvBuffer + offset, sizeof(req.city));
		req.city[sizeof(req.city) - 1] = '\0'; // si assicura che l'ultimo carattere sia il terminatore
		offset += sizeof(req.city);

		// Reverse lookup

		char client_name[NI_MAXHOST];
		char client_ip[INET_ADDRSTRLEN];

		inet_ntop(AF_INET, &(client_address.sin_addr), client_ip, INET_ADDRSTRLEN);

		if(getnameinfo((struct sockaddr*)&client_address, client_len, client_name, NI_MAXHOST, NULL, 0, 0) != 0){
			strcpy(client_name, client_ip);
		}

		printf("Richiesta ricevuta da %s (ip %s): type='%c', city='%s'\n",  client_name, client_ip, req.type, req.city);

		string_lower(req.city);

		for(int i=0; req.city[i] != '\0'; i++){
			if(!isalpha(req.city[i]) && req.city[i] != ' '){
				flag = -1;
			}
		}

		for(int i=0; i<NUM_CITTA; i++){
			if(strcmp(req.city, citta_ammesse[i]) == 0){
				flag = 1;
			}
		}

		//se flag == 1 allora posso verificare il tipo di richiesta, altrimenti la città non è valida

		if(flag == 1){
			//funzione con switch per generare dati
			switch(req.type){
				case 't' :
					response.value = get_temperature();
					response.status = 0;
					response.type = 't';
					break;
				case 'h' :
					response.value = get_humidity();
					response.status = 0;
					response.type = 'h';
					break;
				case 'w' :
					response.value = get_wind();
					response.status = 0;
					response.type = 'w';
					break;
				case 'p' :
					response.value = get_pressure();
					response.status = 0;
					response.type = 'p';
					break;
				default :
					response.status = 2;
					response.type = '\0';
					response.value = 0.0;
			}
		}else if(flag == 0){
			response.status = 1;
			response.type = '\0';
			response.value = 0.0;
		}else{
			response.status = 2;
			response.type = '\0';
			response.value = 0.0;
		}

		char buffer[sizeof(uint32_t) + sizeof(char) + sizeof(float)];
		int send_offset = 0;

		//Serializza status, type e value
		uint32_t net_status = htonl(response.status);
		memcpy(buffer + send_offset, &net_status, sizeof(uint32_t));
		send_offset += sizeof(uint32_t);

		memcpy(buffer + send_offset, &response.type, sizeof(char));
		send_offset += sizeof(char);

		uint32_t temp;
		memcpy(&temp, &response.value, sizeof(float));
		temp = htonl(temp);
		memcpy(buffer + send_offset, &temp, sizeof(float));
		send_offset += sizeof(float);

		if(sendto(my_socket, buffer, send_offset, 0, (struct sockaddr*)&client_address, client_len) < 0){
			printf("sendto() failed.\n");
			continue;
		}
	}

	printf("Server terminated.\n");

	closesocket(my_socket);
	clearwinsock();
	return 0;
} // main end

void string_lower(char* str){
	for(int i=0; str[i] != '\0'; i++){
		str[i] = tolower(str[i]);
	}
}

float get_temperature(){
	return ((float)rand() / (float)RAND_MAX) * 50.0f - 10.0f;
}

float get_humidity(){
	return 20.0f + ((float)rand() / (float)RAND_MAX) * 80.0f;
}

float get_wind(){
	return ((float)rand() / (float)RAND_MAX) * 100.0f;
}

float get_pressure(){
	return 950.0f +((float)rand() / (float)RAND_MAX) * 100.0f;
}
