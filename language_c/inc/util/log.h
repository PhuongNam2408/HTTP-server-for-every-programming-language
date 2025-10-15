/**
 * @author PhuongNam2408
 * @file log.h
 */

#ifndef __LOG_H__
#define __LOG_H__

#include <stdio.h>
#include <errno.h>

/*******************************************************************************
 ***************************  Defines / Macros  ********************************
 ******************************************************************************/
#define LOG_FILE_PATH ("log.txt")

#define CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(status, success_msg, error_msg) \
do {\
  if (status == -1) {                \
    fprintf(stderr, "ERROR: %s - %s\n", error_msg, strerror(errno));\
    return -1;                        \
  } else {                            \
    printf("%s\n", success_msg);      \
  }\
} while(0);

#define CHECK_STATUS_MINUS_1_PERROR(status, error_msg) \
do {\
  if (status == -1) {                \
    fprintf(stderr, "ERROR: %s - %s\n", error_msg, strerror(errno));\
  }\
} while(0);

#define CHECK_STATUS_NOT_EQUAL_0_LOG_PERROR_RETURN(status, success_msg, error_msg) \
do {\
  if (status != 0) {                \
    fprintf(stderr, "ERROR: %s - %s\n", error_msg, strerror(errno));\
    return -1;                        \
  } else {                            \
    printf("%s\n", success_msg);      \
  }\
} while(0);

/*******************************************************************************
 *********************   GLOBAL FUNCTION PROTOTYPES   **************************
 ******************************************************************************/
int log_init();

#endif /* __LOG_H__ */