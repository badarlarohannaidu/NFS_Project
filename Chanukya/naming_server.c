// Naming server

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>

#define MAX_PATH_LEN 32
#define MAX_PATHS 128

enum CMD_by_NM
{
    CREATE,
    DELETE,
    COPY
};

enum CMD_by_CL
{
    READ,
    WRITE,
    GET_PERM,
    LS
};

enum FILEORDIR
{
    FILE,
    DIR
};

typedef struct
{
    enum CMD_by_NM cmd;
    char path[1024]; // Exl file/dir name to operate on . Ex: if a/b/c.txt is needed path is a/b
    enum FILEORDIR fileordir;
    char fileordir_name[128];
}cmd_by_nm;

typedef struct
{
    enum CMD_by_CL cmd;
    char path[1024]; // Exl file/dir name to operate on . Ex: if a/b/c.txt is needed path is a/b
    enum FILEORDIR fileordir;
    char fileordir_name[128];
}cmd_by_client;

typedef struct{
    char* ss_ip; // IP address of ss
    int port_nm; // Port for NM Connection
    int port_client; // Port for Client Connection
    char acc_paths[MAX_PATH_LEN][MAX_PATHS]; // Accesable paths by SS
}ss;
ss storage_servers[100];

char* nm_ip = "127.0.0.1"; // Naming server IP

int nm_port = 5555; // Naming server port for ss to contact
struct sockaddr_in nm_server_addr;
int nm_server_sockid;

int nm_port_ci = 5566; // Naming server port for client interactions
struct sockaddr_in nm_server_addr_ci;
int nm_server_sockid_ci;

// Initializes Naming server
void init_nm()
{
    nm_server_sockid = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_server_addr.sin_family = AF_INET;
    nm_server_addr.sin_port = htons(nm_port);
    nm_server_addr.sin_addr.s_addr = inet_addr(nm_ip);
    bind(nm_server_sockid,(struct sockaddr *)&nm_server_addr,sizeof(nm_server_addr));
    listen(nm_server_sockid,10);
    nm_port++;

    nm_server_sockid_ci = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_server_addr_ci.sin_family = AF_INET;
    nm_server_addr_ci.sin_port = htons(nm_port_ci);
    nm_server_addr_ci.sin_addr.s_addr = inet_addr(nm_ip);
    bind(nm_server_sockid_ci,(struct sockaddr *)&nm_server_addr_ci,sizeof(nm_server_addr_ci));
    listen(nm_server_sockid_ci,10);
    nm_port_ci++;
}

void issue_cmd(int ss_id,cmd_by_nm cmd,int cp_ss_id)
{
    // establish connection with ss_id
    // Send struct cmd by nm
    // create ss_addr for cp_ss_id and send if operation is cp

    int sockfd = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    struct sockaddr_in cmd_issue_addr;
    cmd_issue_addr.sin_family = AF_INET;
    cmd_issue_addr.sin_port = htons(storage_servers[ss_id].port_nm);
    cmd_issue_addr.sin_addr.s_addr = inet_addr(nm_ip);
    connect(sockfd,(struct sockaddr *) &cmd_issue_addr,sizeof(cmd_issue_addr));
    // cmd_by_nm cmd struct is sent.
    send(sockfd,&cmd,sizeof(cmd),0); 
    if (cmd.cmd==COPY) {
        struct sockaddr_in ss_addr;
        ss_addr.sin_family = AF_INET;
        ss_addr.sin_port = htons(storage_servers[cp_ss_id].port_nm);
        ss_addr.sin_addr.s_addr = inet_addr(nm_ip); 
        // Assuming that nm should send the details of ss_addr of cp_ss_id to ss_id 
        // to perform the operations.
        send(sockfd,(struct sockaddr*)&ss_addr,sizeof(ss_addr),0);
        // ss_addr is now sent
    }
    
}

int ss_id = 0; // Unique number to each ss (nm gives to ss)

int client_id = 0; // Unique number to each client (nm gives to ss) // Helpful when doing multiple clients

void* init_ss(void *ss_sockid)
{
    int sockid = *(int*)ss_sockid; // Use this for conversation
    free(ss_sockid);
    // TO DO
    // 1. Send ss_id to SS
    // 2. Get struct ss from SS. Save it in storage_server[ss_id]

    ssize_t bytes_sent = send(sockid,&ss_id,sizeof(ss_id),0);
    
    ss SS_DETAILS;
    ssize_t bytes_received = recv(sockid,&SS_DETAILS,sizeof(SS_DETAILS),0);

    memcpy(&storage_servers[ss_id],&SS_DETAILS,sizeof(ss)); 
    ss_id++;
}

void* look_for_ss()
{
    struct sockaddr_in ss_addr; // Temp var
    int *ss_sockid; // Temp var
    int ss_addr_len = sizeof(ss_addr);
    while(1)
    {
        ss_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *ss_sockid = accept(nm_server_sockid,(struct sockaddr*)&ss_addr,&ss_addr_len);
        pthread_t accept_ss;
        pthread_create(&accept_ss,NULL,init_ss,(void*)ss_sockid);
    }
}

void* serve_client(void *client_sockid)
{ 
    int sockid = *(int*)client_sockid; // Use this for conversation
    free(client_sockid);
    // TO DO
    // 1. Give it client_id
    client_id++;
    // 2. Get req form client // TODO : Create some nice struct for req , some nice function to serve req
    // 3. Serve request and give feedback or Give it crsponding ss struct for direct communication
}

void* look_for_client()
{
    struct sockaddr_in client_addr; // Temp var
    int *client_sockid; // Temp var
    int client_addr_len = sizeof(client_addr);
    while(1)
    {
        client_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *client_sockid = accept(nm_server_sockid,(struct sockaddr*)&client_addr,&client_addr_len);
        pthread_t accept_client;
        pthread_create(&accept_client,NULL,serve_client,(void*)client_sockid);
    }
}

int main()
{
    init_nm(); // Intializes NS ready to listen

    pthread_t look_ss;
    pthread_create(&look_ss,NULL,look_for_ss,NULL);

    pthread_t look_client;
    pthread_create(&look_client,NULL,look_for_client,NULL);
}