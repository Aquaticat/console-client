#include <iostream>

#include <sys/types.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <syslog.h>
#include <string.h>
#include <map>
#include <string>

#include "control_tools.h"
#include "pclsync_lib.h"
#include "overlay_client.h"

namespace control_tools{

static const int STOP = 0;

enum command_ids_ {
  STARTCRYPTO = 20,
  STOPCRYPTO,
  FINALIZE,
  LISTSYNC,
  ADDSYNC,
  STOPSYNC
};

  
/* SendCall() leaves ret and errm alone when the daemon closes the connection without
 * an answer, so both start from a defined value: free() of an unset pointer aborted
 * this client with "free(): invalid size". */
static void print_failure(const char *what, int ret, const char *errm) {
  std::cout << what << " failed. return is " << ret << " and message is "
            << (errm ? errm : "(none)") << std::endl;
}

/* What SendCall() returns when the connection closed before any answer came. */
static const int NO_ANSWER = -6;

int start_crypto(const char * pass) {
  int ret = 0;
  char* errm = NULL;
  int rc = SendCall(STARTCRYPTO, pass, &ret, &errm);
  if (rc)
    print_failure("Start Crypto", ret, errm);
  else
    std::cout << "Crypto started. "<< std::endl;
  free(errm);
  return rc;
}
int stop_crypto(){
  int ret = 0;
  char* errm = NULL;
  int rc = SendCall(STOPCRYPTO, "", &ret, &errm);
  if (rc)
    print_failure("Stop Crypto", ret, errm);
  else
    std::cout << "Crypto Stopped. "<< std::endl;
  free(errm);
  return rc;
}
int finalize(){
  int ret = 0;
  char* errm = NULL;
  int rc = SendCall(FINALIZE, "", &ret, &errm);
  /* The daemon exits inside its finalize callback, so no answer is the success case. */
  if (rc == NO_ANSWER)
    rc = 0;
  if (rc)
    print_failure("Finalize", ret, errm);
  else
    std::cout << "Exiting ..."<< std::endl;
  free(errm);
  return rc;
}
void process_commands()
{
  std::cout<< "Supported commands are:" << std::endl << "startcrypto <crypto pass>, stopcrypto, finalize, q, quit" << std::endl;
  std::cout<< "> " ;
  for (std::string line; std::getline(std::cin, line);) {
    if (!line.compare("finalize")) {
      finalize();
      break;}
    else if (!line.compare("stopcrypto"))
       stop_crypto();
    else if (!line.compare(0,11,"startcrypto",0,11) && (line.length() > 12))
      start_crypto(line.c_str() + 12);
    else if (!line.compare("q") || !line.compare("quit"))
      break;
    
    std::cout<< "> " ;
  }
}

int daemonize(bool do_commands) {
  pid_t pid, sid;

  pid = fork();
  if (pid < 0) 
    exit(EXIT_FAILURE);
  if (pid > 0) {
    std::cout << "Daemon process created. Process id is: " << pid << std::endl;
    if (do_commands) {
      process_commands();
    }
    else 
      std::cout  << "sudo kill -9 "<<pid<< std::endl<<" To stop it."<< std::endl;
    exit(EXIT_SUCCESS);
  }  
  umask(0);
  /* Open any logs here */        
  sid = setsid();
  if (sid < 0)
    exit(EXIT_FAILURE);
  
  if ((chdir("/")) < 0)
    exit(EXIT_FAILURE);
  close(STDIN_FILENO);
  close(STDOUT_FILENO);
  close(STDERR_FILENO);
  
  if (console_client::clibrary::pclsync_lib::get_lib().init())
     exit(EXIT_FAILURE);
  while (1) {
    sleep(10);
  }
  
}
  
}
