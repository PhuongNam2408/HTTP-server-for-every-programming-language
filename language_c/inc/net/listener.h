/**
 * @author PhuongNam2408
 * @file listener.h
 */

#ifndef __LISTENER_H__
#define __LISTENER_H__

#include <stdint.h>

/*******************************************************************************
 ***************************  Defines / Macros  ********************************
 ******************************************************************************/
#define HTTP_MAX_SOCKET_CONNECTIONS (1)

/*******************************************************************************
 *********************   GLOBAL FUNCTION PROTOTYPES   **************************
 ******************************************************************************/
int listener_tcp_open(int *sock_fd, uint16_t port);
int listener_tcp_wait_for_connection(int sock_fd, int *conn_fd);
void listener_tcp_close_connection(int conn_fd);
#endif /* __LISTENER_H__ */

