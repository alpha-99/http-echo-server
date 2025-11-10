#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdatomic.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdnoreturn.h>
#include "libs/helpers.h"
#include "libs/structs.h"
#include "libs/macros.h"


// global variables
atomic_int threadCounter = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

void renewThread(void *arg) {
  int* acceptedSocket = (int*) arg;
  close(*acceptedSocket);
  pthread_mutex_lock(&mutex);

  threadCounter --;
  // 通知main函数所在的主线程，重新创建新的线程
  pthread_cond_signal(&cond);

  pthread_mutex_unlock(&mutex);
}

noreturn void* acceptConn(void *arg) {
  acceptParams* ap = (acceptParams*) arg;
  int acceptSocket;

  while(1) {
    // 线程添加退出时会自动执行的回调函数
    pthread_cleanup_push(renewThread, &acceptSocket);

    // extracts a request from the queue
    if ((acceptSocket = accept(ap->serverFd, ap->addr, ap->addrLen)) < 0) {
        perror("In accept");
        pthread_exit(NULL);
    }

    // deal with HTTP request
    char reqBuf[HTTP_REQ_BUF];
    bzero(reqBuf, HTTP_REQ_BUF);
    const size_t receivedBytes = read(acceptSocket, reqBuf, HTTP_REQ_BUF);
    if (receivedBytes > 0) {
      char resBuf[HTTP_RES_BUF];

      // retrieve number from query
      pthread_mutex_lock(&mutex);
      const int num = retrieveGETQueryIntValByKey(reqBuf, "num");
      pthread_mutex_unlock(&mutex);

      int fibResult = calcFibonacci(num);
      // follow the format of the http response
      sprintf(resBuf, "HTTP/1.1 200 OK\r\n\r\n%d", fibResult);
      write(acceptSocket, resBuf, strlen(resBuf));
    }

    close(acceptSocket);
    pthread_cleanup_pop(0);
  }
}

int main(int argc, const char* argv[]) {
  // initialize the server setup
  serverSettings ss = { .threadCount = 4 };
  setupServerSetting(argc, argv, &ss);

  int serverFd;
  sockaddr_in address;
  int addrLen = sizeof(address);

  // establish a socket
  if ((serverFd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
    perror("In socket creation");
    exit(EXIT_FAILURE);
  }

  bzero(&address, addrLen);
  address.sin_family = AF_INET;
  address.sin_addr.s_addr = INADDR_ANY; // -> 0.0.0.0
  address.sin_port = htons(PORT); // convert short to byte sequence (大端序)

  // assigns specified address to the socket
  if (bind(serverFd, (sockaddr*) &address, sizeof(address)) < 0) {
    perror("In bind");
    exit(EXIT_FAILURE);
  }

  // mark the socket as a passive socket
  if (listen(serverFd, MAX_LISTEN_CONN) < 0) {
    perror("In listener");
    exit(EXIT_FAILURE);
  }

  printf("\nServer is now listening at port %d:\n\n", PORT);

  // main loop
  while (1) {
    pthread_mutex_lock(&mutex);
    while (threadCounter >= ss.threadCount) {
      pthread_cond_wait(&cond, &mutex);
    }
    pthread_mutex_unlock(&mutex);

    // create new thread to handle the request
    pthread_t threadId;
    acceptParams ap = {serverFd, (sockaddr*) &address, (socklen_t*)&addrLen};
    pthread_create(&threadId, NULL, acceptConn, &ap);
    atomic_fetch_add(&threadCounter, 1);
    printf("[Info] Thread Created: No.%d\n", threadCounter);
}
return EXIT_SUCCESS;
}