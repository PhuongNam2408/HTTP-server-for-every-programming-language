/**
 * @author PhuongNam2408
 * @file main.c
 */

#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <fcntl.h> // open()
#include <unistd.h> // dup2()

#include "net/connection.h"
#include "net/listener.h"
#include "util/log.h"

/*******************************************************************************
 ***************************  Defines / Macros  ********************************
 ******************************************************************************/
#define HTTP_PORT_DEFAULT (8080)

// Struct for storing connection's information
typedef struct {
  int fd;
  struct sockaddr_in address;
  pthread_t thread_id;
} client_info_t;

// Struct for storing multiple client connections
typedef struct {
  client_info_t data[HTTP_MAX_SOCKET_CONNECTIONS];
  int num_of_connecting_client;
} client_info_list_t;

#define UNUSED_PARAMETER(param) ((void) param)

#define CLIENT_BUFFER_SIZE_MAX (1024)

#define HEX_DUMP_BUFFER_SIZE_MAX (4096)
/*******************************************************************************
 *************************** GLOBAL VARIABLES   ********************************
 ******************************************************************************/
static client_info_list_t client_info_list = {
  .num_of_connecting_client = 0,
};
/*******************************************************************************
 ****************************  Local Function   ********************************
 ******************************************************************************/
static void hex_dump(char *start_message, char *buff_hex, size_t buff_size)
{
  // <start_message><XXXXXXXX...>\nNULL
  if (buff_size * 2 + strlen(start_message) + 2 > HEX_DUMP_BUFFER_SIZE_MAX) {
    printf("Size too large, buff_size = %lu, start_message len = %lu\n", buff_size, strlen(start_message));
    return;
  }

  char buffer[HEX_DUMP_BUFFER_SIZE_MAX];
  int ret_size;
  size_t buffer_index = 0;

  strncpy(buffer, start_message, HEX_DUMP_BUFFER_SIZE_MAX);

  buffer_index += strlen(start_message);

  for(int i = 0; i < buff_size; i++) {
    ret_size = snprintf(buffer + buffer_index, HEX_DUMP_BUFFER_SIZE_MAX, "%02X", buff_hex[i]);
    buffer_index += ret_size;
  }

  snprintf(buffer + buffer_index, HEX_DUMP_BUFFER_SIZE_MAX, "\n");

  printf("%s", buffer);
}

 /*******************************************************************************
 ****************************  Local Function   ********************************
 ******************************************************************************/
/**
 * @brief thread handler for each connection from a client
 * 
 * Receive the data from client and log to console
 */
static void* client_connection_thread_handler(void *arg)
{
  int client_index = *((int *)arg);
  size_t ret_size;
  int client_conn_fd = client_info_list.data[client_index].fd;
  char buffer[CLIENT_BUFFER_SIZE_MAX];
  printf("Receiving data from client_index = %d, thread_id = %lu, fd = %d...\n",
         client_index,
         client_info_list.data[client_index].thread_id,
         client_conn_fd);

  while (1) {
    // Read all the data of the client_fd, print it out
    ret_size = recv(client_conn_fd, buffer, CLIENT_BUFFER_SIZE_MAX, 0);
    CHECK_STATUS_MINUS_1_PERROR(ret_size, 
                                "recv from client failed");
    if (ret_size == 0) {;
      // Connection with client has been closed. We should delete the thread and clean all necessary resource
      printf("Connection with client_index = %d has been closed!!!\n", client_index);
      return NULL;
    } else {
      buffer[ret_size] = '\0';
      printf("\n----------------BEGIN RECEIVED DATA----------------\n");
      printf("%s", buffer);
      hex_dump("\nStart HEX DUMP: ", buffer, strlen(buffer));
      printf("\n-----------------END RECEIVED DATA----------------\n");
    }
  }
}

/*******************************************************************************
 **************************   GLOBAL FUNCTIONS   *******************************
 ******************************************************************************/
int main(void) {
  int status, connfd = -1, log_fd;
  int thread_data_list[HTTP_MAX_SOCKET_CONNECTIONS];

  status = log_init();
  printf("log_init with status = %d\n", status);

  while (1) {
    status = listener_tcp_open_and_wait_for_conn(HTTP_PORT_DEFAULT, &connfd);
    if (status == 0 && connfd != -1) {
      status = connection_handler(connfd);
      if (status == 0) {
        // Closing the connection to indicate that the TCP connection alway closes after a GET request.
        status = listener_tcp_close();
      }
    }

      int client_index = client_info_list.num_of_connecting_client;
      thread_data_list[client_index] = client_index;
      
      client_info_list.data[client_index].fd = connfd;
      memcpy(&client_info_list.data[client_index].address, &client_addr, sizeof(client_addr));

      status = pthread_create(&client_info_list.data[client_index].thread_id,
                              NULL,
                              (void *)client_connection_thread_handler,
                              &thread_data_list[client_index]);
      CHECK_STATUS_NOT_EQUAL_0_LOG_PERROR_RETURN(status,
                                                 "Pthread create success",
                                                 "Pthread create failed");

      client_info_list.num_of_connecting_client++;
  }

  return 0;
}