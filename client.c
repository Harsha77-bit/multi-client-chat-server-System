#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define LENGTH 2048
#define NAME_LEN 32

volatile sig_atomic_t flag = 0;
int sockfd = 0;
char name[NAME_LEN];

void str_overwrite_stdout() {
    printf("\r%s", "> ");
    fflush(stdout);
}

void str_trim_lf(char* arr, int length) {
    for(int i = 0; i < length; i++) { // trim \n
        if(arr[i] == '\n') {
            arr[i] = '\0';
            break;
        }
    }
}

void catch_ctrl_c_and_exit(int sig) {
    flag = 1;
}

void* send_msg_handler(void* arg) {
    char message[LENGTH] = {};
    while(1) {
        str_overwrite_stdout();
        fgets(message, LENGTH, stdin);
        str_trim_lf(message, LENGTH);

        if (strcmp(message, "exit") == 0) {
            send(sockfd, message, strlen(message), 0);
            break;
        } else {
            send(sockfd, message, strlen(message), 0);
        }
        bzero(message, LENGTH);
    }
    flag = 1;
    return NULL;
}

void* recv_msg_handler(void* arg) {
    char message[LENGTH] = {};
    while(1) {
        int receive = recv(sockfd, message, LENGTH, 0);
        if (receive > 0) {
            printf("\r%s", message);
            str_overwrite_stdout();
        } else if (receive == 0) {
            break;
        }
        bzero(message, LENGTH);
    }
    return NULL;
}

int main(){
    char *ip = "127.0.0.1";
    int port = 8080;

    printf("Please enter your name: ");
    fgets(name, NAME_LEN, stdin);
    str_trim_lf(name, NAME_LEN);

    if (strlen(name) < 2 || strlen(name) >= NAME_LEN-1) {
        printf("Name must be between 2 and 31 characters.\n");
        return EXIT_FAILURE;
    }

    struct sockaddr_in server_addr;

    // Socket settings
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(ip);
    server_addr.sin_port = htons(port);

    // Connect to Server
    int err = connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr));
    if (err == -1) {
        printf("ERROR: connect\n");
        return EXIT_FAILURE;
    }

    // Send name
    send(sockfd, name, NAME_LEN, 0);

    printf("=== WELCOME TO THE CHAT ===\n");

    pthread_t send_msg_thread, recv_msg_thread;
    pthread_create(&send_msg_thread, NULL, &send_msg_handler, NULL);
    pthread_create(&recv_msg_thread, NULL, &recv_msg_handler, NULL);

    while (1) {
        if(flag) {
            printf("\nBye\n");
            break;
        }
    }

    close(sockfd);

    return EXIT_SUCCESS;
}