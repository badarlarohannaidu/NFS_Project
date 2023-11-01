// Storage server

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define MAX_PATH_LEN 32
#define MAX_PATHS 128

char home_dir[1024];

enum FILEORDIR
{
    iFILE,
    DIR
};

typedef struct
{
    char path[1024];
    enum FILEORDIR fileordir;
    char fileordir_name[128];
}file;

enum CMD_by_CL
{
    READ,
    WRITE,
    GET_PERM,
    LS
};

void read(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // Read file and send to client_sockid
}

void write(int client_sockid,file f,char buff)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // Write buff to file
}

void size_and_permissions(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // send req details to client
}

int create_file(file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // create file
    // return 0 -> succesful or error code (as of now ret 1)
}

int delete_file(file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // delete file
    // return 0 -> succesful or error code (as of now ret 1)
}

int server_id;

typedef struct{
    char* ss_ip; // IP address of ss
    int port_nm; // Port for NM Connection
    int port_client; // Port for Client Connection
    char* acc_paths[MAX_PATHS]; // Accesable paths by SS
}ss;
ss server;

int ss_port_nm = 5454; // ss port for ss to contact
struct sockaddr_in ss_addr_nm;
int ss_sockid_nm;

int ss_port_ci = 4545; // ss port for client interactions
struct sockaddr_in ss_addr_ci;
int ss_sockid_ci;

void init_ss()
{
    server.ss_ip = "127.0.0.1";
    server.port_nm = ss_port_nm;
    server.port_client = ss_port_ci;
    for(int i = 0 ; i < MAX_PATHS ; i++)
    {
        server.acc_paths[i] = (char*)malloc(sizeof(char)*MAX_PATH_LEN);
        server.acc_paths[i] = NULL;
    }
    // TO DO
    // 1. Similar to init_nm(), two seperate connections 1 for nm, 1 for client by ss_sockid_nm, ss_sockid_ci 
}


// Send struct ss to nm and recieve server id
void* connect_nm()
{
    // TO DO
    // 1. Connect to nm server via port_nm of server
    // 2. Check init_ss() in nm.c to do recv and send
    
    // Close connection
}

void* serve_client(void *client_sockid)
{ 
    int sockid = *(int*)client_sockid; // Use this for conversation
    free(client_sockid);
    // TO DO
    // 1. Get req form client // TODO : Create some nice struct for req , some nice function to serve req
    // 2. Serve request and give feedback or Give it crsponding ss struct for direct communication
    // *** Searching for ss
    // 3. functions like read,write, get size per
}

void* look_for_client()
{
    struct sockaddr_in client_addr; // Temp var
    int *client_sockid; // Temp var
    int client_addr_len = sizeof(client_addr);
    while(1)
    {
        client_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *client_sockid = accept(ss_sockid_ci,(struct sockaddr*)&client_addr,&client_addr_len);
        pthread_t accept_client;
        pthread_create(&accept_client,NULL,serve_client,(void*)client_sockid);
    }
}

void* nm_command()
{
    struct sockaddr_in nm_addr; // Temp var
    int nm_addr_len = sizeof(nm_addr);
    int socket = accept(ss_sockid_nm,(struct sockaddr*)&nm_addr,&nm_addr_len);
    while(1)
    {
        // Recv struct cmd_by_nm also struct addr if cmd is copy
        // Sep function for create delete copy are to be written
    }
}

int main()
{
    init_ss();

    pthread_t nm_connect;
    pthread_create(nm_connect,NULL,connect_nm,NULL);

    pthread_t nm_cmd;
    pthread_create(nm_cmd,NULL,nm_command,NULL);

    pthread_t look_client;
    pthread_create(&look_client,NULL,look_for_client,NULL);
}

