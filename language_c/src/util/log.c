/**
 * @author PhuongNam2408
 * @file log.c
 */

#include <fcntl.h> // open()

#include "util/log.h"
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
int log_init(void)
{
  int log_fd, status;
  log_fd = open(LOG_FILE_PATH, O_CREAT | O_RDWR | O_TRUNC);
  CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(log_fd,
                                         "open log.txt success",
                                         "open log.txt failed");

  status = dup2(log_fd, 1);
  CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(status,
                                         "dup2 stdout success",
                                         "dup2 stdout failed");
  
  status = close(log_fd);
  CHECK_STATUS_MINUS_1_LOG_PERROR_RETURN(status,
                                         "close log_fd success",
                                         "close log_fd failed");
  
  printf("The log is redirected to the file %s\n", LOG_FILE_PATH);

}