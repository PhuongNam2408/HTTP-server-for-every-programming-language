/**
 * @author PhuongNam2408
 * @file listener.c
 */

#include <sys/socket.h>
#include <arpa/inet.h> // inet_ntoa()
#include <netinet/in.h> // struct sockaddr_in

#include "util/log.h"

#include "net/listener.h"
/*******************************************************************************
 ***************************  Defines / Macros  ********************************
 ******************************************************************************/

/*******************************************************************************
 *************************** GLOBAL VARIABLES   ********************************
 ******************************************************************************/

/*******************************************************************************
 ****************************  Local Function   ********************************
 ******************************************************************************/

/*******************************************************************************
 **************************   GLOBAL FUNCTIONS   *******************************
 ******************************************************************************/
int listener_tcp_open(int *sock_fd, uint16_t port)
{
  // Verify the parameter
  if (sock_fd == NULL) {
    printf("ERROR: NULL parameter\n");
    return -1;
  }
  int status;
  const int enable_reuseaddress = 1;
  struct sockaddr_in server_addr;

  // Create a socket
  *sock_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (*sock_fd < 0) {
    printf("Socket creation failed with fd = %d\n", *sock_fd);
    return -1;
  } else {
    printf("Socket created\n");
  }

  // Setsockopt for reusing Address and port
  status = setsockopt(*sock_fd, SOL_SOCKET, SO_REUSEADDR, &enable_reuseaddress, sizeof(enable_reuseaddress));
  CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(status, 
                                         "setsockopt with SO_REUSEADDR success", 
                                         "setsockopt with SO_REUSEADDR failed");

  memset(&server_addr, 0, sizeof(server_addr));
  
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(port);

  status = bind(*sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr));
  CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(status, 
                                         "bind success", 
                                         "bind failed");

  status = listen(*sock_fd, HTTP_MAX_SOCKET_CONNECTIONS);
  CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(status, 
                                         "listen success", 
                                         "listen failed");

  printf("Socket is listening at %s:%d ...\n", inet_ntoa(server_addr.sin_addr), port);
}

int listener_tcp_wait_for_connection(int sock_fd, int *conn_fd)
{
  // Verify the parameter
  if (conn_fd == NULL) {
    printf("ERROR: NULL parameter\n");
    return -1;
  }
  struct sockaddr_in client_addr;
  socklen_t len;
  
  *conn_fd = accept(sock_fd, (struct sockaddr *)&client_addr, &len);
  if (*conn_fd < 0 || len != sizeof(client_addr)) {
    printf("Socket accept a new connection failed with connfd = %d with received_len = %u\n", 
          *conn_fd,
          len);
    return -1;
  } else {
    printf("Socket accepted a new connection with "
      "*conn_fd = %d, "
      "received address len = %u, "
      "client ip address family = %u, "
      "client ip address = %s:%d\n",
      *conn_fd,
      len,
      client_addr.sin_family,
      inet_ntoa(client_addr.sin_addr),
      client_addr.sin_port);
  }

  // Return success
  return 0;
}

void listener_tcp_close_connection(int conn_fd)
{
  
}