/**
 * Skeleton file for server.c
 * 
 * You are free to modify this file to implement the server specifications
 * as detailed in Assignment 3 handout.
 * 
 * As a matter of good programming habit, you should break up your imple-
 * mentation into functions. All these functions should contained in this
 * file as you are only allowed to submit this file.
 */ 

#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>

// Extra Methods
void error(const char *msg){
    printf("ERROR: %s\n", msg);
    exit(1);
}

void convertStringToLower(char *str){
    for (int i = 0; i < strlen(str); i++){
        str[i] = tolower((unsigned char)str[i]);
    }
}

void changeMsg(char *str, char *new){
    memset(str, 0 ,100);
    strncpy(str, new, strlen(new));
}


// PART 1 to 5
void createSocket(int *fd){
    // File descriptor
    *fd = socket(AF_INET, SOCK_STREAM, 0);
    // Check if system call was unsuccessful (-1)
    if(*fd == -1) error("Error creating socket");
    printf("Socket Created\n");
}

void createAddress(struct sockaddr_in *addr, int *port){
    addr->sin_family = AF_INET;
    addr->sin_port = htons(*port);
    addr->sin_addr.s_addr = INADDR_ANY;

    printf("Address Created\n");
}

void bindAddressToSocket(struct sockaddr_in *addr, int *fd){
    int ret;
    ret = bind(*fd, (struct sockaddr *)addr, sizeof(*addr));
    if(ret == 1) error("Error binding");
    printf("Bind Successful\n");
}

void listenForRequests(int *fd){
    // Check the socket maximum connections that can be stored.
    printf("Attempting to Listen\n");
    if(listen(*fd, SOMAXCONN) < 0){
        error("Error listening for connections");
        exit(0);
    }
    printf("Listening Successful.\n");
}

void acceptClientConnection(int *client_fd, int *fd){
    struct sockaddr_in client_addr;
    int addrlen = sizeof(client_addr);
    *client_fd = accept(*fd,(struct sockaddr *)&client_addr, (socklen_t*)&addrlen);
    if(*client_fd < 0) error("Error accepting client");
    printf("Accepted Client\n");
}

void sendMessageToClient(int *client_fd, char *msg){
    int len = send(*client_fd, msg, strlen(msg), 0);
    if(len < 0){
        close(*client_fd);
        error("Error sending message");
    }
    printf("Send Message Successful.\n");
}

void receiveReplyFromClient(int *client_fd, int *fd, char *reply){
    memset(reply, 0, 100);
    int len = read(*client_fd, reply, 100);
    if(len < 0) error("Error reading from client socket");
    printf("Read Message Successful.\n");
}

void getFilename(char filename[], char *reply){
    int i, j;
    for(i = 4; i < strlen(reply); i++) 
        filename[i-4] = reply[i];
    filename[i-4] = '\0';

    // Strips off any leading new line, etc
    filename[strcspn(filename, "\r\n")] = '\0';
}

void getAction(int *client_fd, char *msg, char *reply){
    // checking if file has .txt and length must be > 9 as "get .txt" is 9 chars
    if(strstr(reply, ".txt") != NULL && strlen(reply) > 9){
        char filename[50] = "";
        getFilename(filename, reply);

        FILE *file;
        file = fopen(filename, "r");
        if(file == NULL){
            changeMsg(msg, "SERVER 404 Not Found\n");
            return;
        }

        // Send file contents
        char content[1024] = "SERVER 200 OK\n\n";
        char line[128];

        while (fgets(line, sizeof(line), file)) strcat(content, line);
        strcat(content, "\n\n");

        fclose(file);

        //changeMsg(msg, content);
        
        sendMessageToClient(client_fd, content);
        changeMsg(msg, "");

        printf("Get Action Successful.\n");
    }
    else changeMsg(msg, "SERVER 500 Get Error\n");
}

void putAction(int *client_fd, int* fd, char *msg, char *reply){
    if(strstr(reply, ".txt") != NULL && strlen(reply) > 9){
        char filename[50] = "";
        getFilename(filename, reply);

        FILE *file;
        file = fopen(filename, "w");
        if(file == NULL){
            changeMsg(msg, "SERVER 501 Put Error\n");
            return;
        }

        int empty_line_count = 0;
        char content[1000];
        while(1){
            receiveReplyFromClient(client_fd, fd, content);
            fprintf(file, "%s", content);

            if(strcmp(content, "\n") == 0) empty_line_count++;
            else empty_line_count = 0;

            if(empty_line_count == 2) break;
        }
        fclose(file);
        changeMsg(msg, "SERVER 201 Created\n");
        printf("Put Action Successful");
    }
    else changeMsg(msg, "SERVER 502 Command Error\n");
}

void handleReplies(int *client_fd, int *fd, char *msg, char *reply){
    changeMsg(msg, "Hello\n");

    while(1){
        sendMessageToClient(client_fd, msg);
        receiveReplyFromClient(client_fd, fd, reply);

        convertStringToLower(reply);

        if(strcmp(reply, "bye\n") == 0){
            printf("Closing Connection\n");
            close(*client_fd);
            break;
        }
        else if(strncmp(reply, "get\n", 3) == 0) getAction(client_fd, msg, reply);
        else if(strncmp(reply, "put\n", 3) == 0) putAction(client_fd, fd, msg, reply);
        else changeMsg(msg, "SERVER 502 Command Error\n");
    }
}


/**
 * The main function should be able to accept a command-line argument
 * argv[0]: program name
 * argv[1]: port number
 * 
 * Read the assignment handout for more details about the server program
 * design specifications.
 */ 
int main(int argc, char *argv[])
{   
    // Check arguments
    if(argc != 2) return -1;
    int port = atoi(argv[1]);
    if(port < 1024) return -1;

    int fd, client_fd;
    struct sockaddr_in addr;
    char msg[100], reply[100];

    createSocket(&fd);
    createAddress(&addr, &port);
    bindAddressToSocket(&addr, &fd);
    listenForRequests(&fd);

    while(1){ 
        acceptClientConnection(&client_fd, &fd);
        handleReplies(&client_fd, &fd, msg, reply);
    }
    close(client_fd);
    return 0;
}

