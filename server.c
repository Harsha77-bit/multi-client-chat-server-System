#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>

#define PORT 8080
#define MAX_CLIENTS 100
#define BUFFER_SZ 2048
#define NAME_LEN 32

typedef struct {
    struct sockaddr_in address;
    int sockfd;
    int uid;
    char name[NAME_LEN];
} client_t;

client_t *clients[MAX_CLIENTS];
pthread_mutex_t clients_mutex = PTHREAD_MUTEX_INITIALIZER;
static int uid = 10;

// Add client to queue
void queue_add(client_t *cl){
    pthread_mutex_lock(&clients_mutex);
    for(int i=0; i < MAX_CLIENTS; ++i){
        if(!clients[i]){
            clients[i] = cl;
            break;
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// Remove client from queue
void queue_remove(int uid){
    pthread_mutex_lock(&clients_mutex);
    for(int i=0; i < MAX_CLIENTS; ++i){
        if(clients[i]){
            if(clients[i]->uid == uid){
                clients[i] = NULL;
                break;
            }
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// Send message to all clients except sender
void send_message(char *s, int uid){
    pthread_mutex_lock(&clients_mutex);
    for(int i=0; i<MAX_CLIENTS; ++i){
        if(clients[i]){
            if(clients[i]->uid != uid){
                if(write(clients[i]->sockfd, s, strlen(s)) < 0){
                    perror("ERROR: write to descriptor failed");
                    break;
                }
            }
        }
    }
    pthread_mutex_unlock(&clients_mutex);
}

// Handle communication with the client
void *handle_client(void *arg){
    char buff_out[BUFFER_SZ];
    char name[NAME_LEN];
    int leave_flag = 0;

    client_t *cli = (client_t *)arg;

    // Name
    if(recv(cli->sockfd, name, NAME_LEN, 0) <= 0 || strlen(name) < 2 || strlen(name) >= NAME_LEN-1){
        printf("Didn't enter the name.\n");
        leave_flag = 1;
    } else{
        strncpy(cli->name, name, NAME_LEN);
        sprintf(buff_out, "%s has joined\n", cli->name);
        printf("%s", buff_out);
        send_message(buff_out, cli->uid);
    }

    bzero(buff_out, BUFFER_SZ);

    while(1){
        if (leave_flag) break;
        int receive = recv(cli->sockfd, buff_out, BUFFER_SZ, 0);
        if (receive > 0){
            if(strlen(buff_out) > 0){
                if(strncmp(buff_out, "exit", 4) == 0){
                    sprintf(buff_out, "%s has left\n", cli->name);
                    printf("%s", buff_out);
                    send_message(buff_out, cli->uid);
                    leave_flag = 1;
                } else {
                    char message[BUFFER_SZ + NAME_LEN];
                    snprintf(message, sizeof(message), "%s: %s", cli->name, buff_out);
                    printf("%s", message);
                    send_message(message, cli->uid);
                }
            }
        } else if (receive == 0 || strcmp(buff_out, "exit") == 0){
            sprintf(buff_out, "%s has left\n", cli->name);
            printf("%s", buff_out);
            send_message(buff_out, cli->uid);
            leave_flag = 1;
        } else {
            printf("ERROR: -1\n");
            leave_flag = 1;
        }
        bzero(buff_out, BUFFER_SZ);
    }

    close(cli->sockfd);
    queue_remove(cli->uid);
    free(cli);

    pthread_detach(pthread_self());

    return NULL;
}

int main(){
    int listenfd = 0, connfd = 0;
    struct sockaddr_in serv_addr, cli_addr;
    pthread_t tid;

    // Socket settings
    listenfd = socket(AF_INET, SOCK_STREAM, 0);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    serv_addr.sin_port = htons(PORT);

    // Bind
    if(bind(listenfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0){
        perror("ERROR: Socket binding failed");
        return EXIT_FAILURE;
    }

    // Listen
    if(listen(listenfd, 10) < 0){
        perror("ERROR: Socket listening failed");
        return EXIT_FAILURE;
    }
    printf("=== WELCOME TO THE CHATROOM ===\n");

    while(1){
        socklen_t clilen = sizeof(cli_addr);
        connfd = accept(listenfd, (struct sockaddr*)&cli_addr, &clilen);

        // Check for max clients
        if((uid-10) >= MAX_CLIENTS){
            printf("Max clients reached. Connection rejected: ");
            printf("%d.%d.%d.%d\n",
                cli_addr.sin_addr.s_addr & 0xff,
                (cli_addr.sin_addr.s_addr & 0xff00) >> 8,
                (cli_addr.sin_addr.s_addr & 0xff0000) >> 16,
                (cli_addr.sin_addr.s_addr & 0xff000000) >> 24);
            close(connfd);
            continue;
        }

        // Client settings
        client_t *cli = (client_t *)malloc(sizeof(client_t));
        cli->address = cli_addr;
        cli->sockfd = connfd;
        cli->uid = uid++;

        queue_add(cli);
        pthread_create(&tid, NULL, &handle_client, (void*)cli);
        sleep(1);
    }

    return EXIT_SUCCESS;
}