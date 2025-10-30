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

/**
 * Error method
 * When there's an error, this method will be called
 * to print the error, then exit.
 */
void error(const char *msg){
    printf("ERROR: %s\n", msg);
    exit(1);
}

/**
 * Converts every character in a string to lowercase
 * Only first 3 chars because only need to lower:
 * get, put, and bye.
 */
void convertStringToLower(char *str){
    for (int i = 0; i < 3; i++){
        str[i] = tolower((unsigned char)str[i]);
    }
}

/**
 * Changes a string to the new given string
 */
void changeMsg(char *str, char *new){
    memset(str, 0 ,100);
    strncpy(str, new, strlen(new));
}


/**
 * Creates socket by using the socket() system call
 * Creates address.
 */
void createSocket(int *fd, struct sockaddr_in *addr, int *port){
    // File descriptor
    *fd = socket(AF_INET, SOCK_STREAM, 0);
    // Check if system call was unsuccessful (-1)
    if(*fd == -1) error("Error creating socket");
    printf("Socket Created\n");

    addr->sin_family = AF_INET;
    addr->sin_port = htons(*port);
    addr->sin_addr.s_addr = INADDR_ANY;

    printf("Address Created\n");
}

/**
 * Binds address to socket.
 */
void bindAddressToSocket(struct sockaddr_in *addr, int *fd){
    int ret;
    ret = bind(*fd, (struct sockaddr *)addr, sizeof(*addr));
    if(ret == -1) error("Error binding");
    printf("Bind Successful\n");
}

/**
 * Listens for requests
 */
void listenForRequests(int *fd){
    // Check the socket maximum connections that can be stored.
    printf("Attempting to Listen\n");
    if(listen(*fd, SOMAXCONN) < 0){
        error("Error listening for connections");
        exit(0);
    }
    printf("Listening Successful.\n");
}

/**
 * Accept incoming  client connection. 
 */
void acceptClientConnection(int *client_fd, int *fd){
    struct sockaddr_in client_addr;
    int addrlen = sizeof(client_addr);

    // Getting client file descriptor
    *client_fd = accept(*fd,(struct sockaddr *)&client_addr, (socklen_t*)&addrlen);
    if(*client_fd < 0) error("Error accepting client");
    printf("Accepted Client\n");
}

/**
 * Sending specified message to client 
 */
void sendMessageToClient(int *client_fd, char *msg){
    int len = send(*client_fd, msg, strlen(msg), 0);
    if(len < 0){
        close(*client_fd);
        error("Error sending message");
    }
    printf("Send Message Successful.\n");
}

/**
 * Receive incoming replies from client.
 */
void receiveReplyFromClient(int *client_fd, int *fd, char *reply){
    memset(reply, 0, 100);
    int len = read(*client_fd, reply, 100);
    if(len < 0) error("Error reading from client socket");
    printf("Read Message Successful.\n");
}

/**
 * Geting filename by removing "GET " from the reply,
 * and strip off any leading new lines.
 */
void getFilename(char filename[], char *reply){
    int i;

    // Start at index 4 to get everything after "get " or put or bye.
    for(i = 4; i < strlen(reply); i++){ 
        // Stops reading from reply once it's a white space.
        if(isspace((unsigned char) reply[i])) break;
        filename[i-4] = reply[i];
    }
    // Add Null Terminator in the End
    filename[i-4] = '\0';

    // Strips off any new line, etc
    filename[strcspn(filename, "\r\n")] = '\0';
}

/**
 * Actions taken when reply is "get file.txt"
 * Sends contents of specified file back to the client.
 */
void getAction(int *client_fd, char *msg, char *reply){
    // checking if file has .txt and length must be > 9 as "get .txt" is 9 chars

    // Get filename from reply
    char filename[50] = "";
    getFilename(filename, reply);

    // Check if no file name was specified.
    if(strlen(filename) == 0 || reply[3] != ' '){
        changeMsg(msg, "SERVER 500 Get Error\n");
        sendMessageToClient(client_fd, msg);
        return;
    }

    // Get File
    FILE *file;
    file = fopen(filename, "r");

    // Check if file-opening was unsuccessful
    if(file == NULL){
        changeMsg(msg, "SERVER 404 Not Found\n");
        sendMessageToClient(client_fd, msg);
        return;
    }

    // Get and store file contents
    char content[1024] = "SERVER 200 OK\n\n";
    char line[256];
    while (fgets(line, sizeof(line), file)) strcat(content, line);
    
    // Checking if the end is double \n
    fseek(file, -2, SEEK_END);
    if(!(fgetc(file) == '\n' && fgetc(file) == '\n')) strcat(content, "\n\n");


    // Send contents of file to client.
    fclose(file);
    changeMsg(msg, "SERVER 200 OK\n");
    sendMessageToClient(client_fd, content);
    printf("Get Successful.\n");    
}

/**
 * Actions taken when reply is "put file.txt"
 * Writes every message from client to the specified file.
 */
void putAction(int *client_fd, int* fd, char *msg, char *reply){
    
    // Get the filename
    char filename[50] = "";
    getFilename(filename, reply);

    // Get file.
    FILE *file;
    file = fopen(filename, "w");

    // Check if file-opening was successful
    if(file == NULL){
        changeMsg(msg, "SERVER 501 Put Error\n");
        sendMessageToClient(client_fd, msg);
        return;
    }

    // Get and store the contents of the file.
    int empty_line_count = 0;
    char content[1000];

    // Keep receiving replies and  writing to file until double \n
    while(1){
        receiveReplyFromClient(client_fd, fd, content);
        fprintf(file, "%s", content);

        if(strcmp(content, "\n") == 0) empty_line_count++;
        else empty_line_count = 0;

        if(empty_line_count == 2) break;
    }
    fclose(file);

    // Send confirmation message to Client
    changeMsg(msg, "SERVER 201 Created\n");
    sendMessageToClient(client_fd, msg);
    printf("Put Successful\n");
}

/**
 * Actions taken if user replies "bye"
 */
void byeAction(int *client_fd, int *noBye){
    printf("Closing Connection\n");
    close(*client_fd);

    // Sets boolean no bye to false, meaning bye has occured.
    *noBye = 0;
}

/**
 * Actions taken when user doesn't reply 
 * "bye", "get", or "put"
 */
void otherAction(int *client_fd, char *msg){
    changeMsg(msg, "SERVER 502 Command Error\n");
    sendMessageToClient(client_fd, msg);
}

/**
 * Handling all incoming replies from client
 */
void handleReplies(int *client_fd, int *fd, char *msg, char *reply){
    
    // Initial message to client
    changeMsg(msg, "HELLO\n");
    sendMessageToClient(client_fd, msg);

    // boolean to check if bye has occured or not.
    int noBye = 1;
    while(noBye){
        receiveReplyFromClient(client_fd, fd, reply);
        convertStringToLower(reply);

        if(strcmp(reply, "bye\n") == 0) byeAction(client_fd, &noBye);
        else if(strncmp(reply, "get", 3) == 0) getAction(client_fd, msg, reply);
        else if(strncmp(reply, "put", 3) == 0) putAction(client_fd, fd, msg, reply);
        else otherAction(client_fd, msg);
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

    // Intitialise socket 
    createSocket(&fd, &addr, &port);
    bindAddressToSocket(&addr, &fd);
    listenForRequests(&fd);

    // always loop the server.
    while(1){ 
        acceptClientConnection(&client_fd, &fd);
        pid_t p = fork();

        if(p == 0) handleReplies(&client_fd, &fd, msg, reply); // Child
        else if(p > 0) close(client_fd); // Parent
        else handleReplies(&client_fd, &fd, msg, reply); // Unsuccessful fork
    }

    close(fd);
    close(client_fd);
    return 0;
}

