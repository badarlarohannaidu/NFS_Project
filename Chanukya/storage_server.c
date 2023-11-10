// Storage server

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include<dirent.h>
#include <errno.h>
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

enum CMD_by_NM
{
    CREATE,
    DELETE,
    COPY
};

typedef struct
{
    enum CMD_by_NM cmd;
    char path[1024]; // Exl file/dir name to operate on . Ex: if a/b/c.txt is needed path is a/b
    enum FILEORDIR fileordir;
    char fileordir_name[128];
}cmd_by_nm;

void iread(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // Read file and send to client_sockid
     int fd;
  char buff[1000000];
  fd = open(path, O_RDONLY, 0777); /*Here I am opening the file according to their modes and permissions*/
  int k = lseek(fd, 0, SEEK_END);
  int m, n;
  /*I set the file pointer to the end of the file+1*/
  while (k >= 0)
  { 
    if (k < 1000000)
    {
      m = k ;
      k = 0;
    }
    else
    {
      k-= 1000000;
      m = 1000000;
    }
    lseek(fd, k, SEEK_SET);
    n = read(fd, buff, m);
    if (n <= 0)
    {
      break;
    }
    else {
        if (send(client_sockid, buff, m, 0) == -1) {
            perror("Perry the Platypus");
        }
    }
  }
  strcpy(buff,"STOP");
  if (send(client_sockid, buff, m, 0) == -1) {
            perror("Perry the Platypus");
        }
  close(fd);
}

void iwrite(int client_sockid,file f,char* buff)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // Write buff to file
     int fd;
  char buff[1000000];
  fd = open(path, O_WRONLY, 0777); /*Here I am opening the file according to their modes and permissions*/
  int k = lseek(fd, 0, SEEK_END);
  if(write(fd, buff, sizeof(buff))>=0){
    char buff2[20];
    strcpy(buff2,"Success");
    send(client_sockid, buff, sizeof(buff), 0);
  }
  close(fd);
}

void size_and_permissions(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // send req details to client
    struct stat fileStat;

    if (stat(path, &fileStat) == 0) {
        printf("File: %s\n", path);
        printf("Size: %ld bytes\n", fileStat.st_size);
        printf("Permissions: %o\n", fileStat.st_mode & 0777);
        
        // Convert and print timestamps
        printf("Last Access Time: %s", ctime(&fileStat.st_atime));
        printf("Last Modification Time: %s", ctime(&fileStat.st_mtime));
        printf("Last Status Change Time: %s", ctime(&fileStat.st_ctime));
        char message[1024];
snprintf(message, sizeof(message), "File: %s\nSize: %ld bytes\nPermissions: %o\nLast Access Time: %sLast Modification Time: %sLast Status Change Time: %s",
path, fileStat.st_size, fileStat.st_mode & 0777, ctime(&fileStat.st_atime), ctime(&fileStat.st_mtime), ctime(&fileStat.st_ctime));

        // Send the message to the client
        send(client_sockid, message, strlen(message), 0);
    } else {
        perror("stat");
    }

}

int create_file(file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // create file
    // return 0 -> succesful or error code (as of now ret 1)
    if(f.fileordir==DIR){
        mkdir(path,0777);
        return 1;
    }
    else if(f.fileordir==iFILE){
        int file_descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        close(file_descriptor);
        return 2;
    }
    return 0;
}

int delete_file(file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    // delete file
    // return 0 -> succesful or error code (as of now ret 1)
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);

    if (remove(path) == 0) {
        return 0; // File deleted successfully
    } else {
        perror("Error deleting file");
        return 1; // You can use a more specific error code if needed
    }
}
void ilist (int client_sockid,file f) {
   DIR* dr;
   char path[1024]; // Use this
      struct dirent *en;
    snprintf(path, sizeof(path), "%s/%s", home_dir, f.path);
    dr=opendir(path);
    dr=opendir(path);
     if (dr) {
        while ((en = readdir(dr)) != NULL) {
            // Get the file's status to check if it's a directory
            struct stat st;
            char full_path[1024];
            sprintf(full_path, "%s/%s", path, en->d_name);
            if (stat(full_path, &st) == 0) {
                if (S_ISDIR(st.st_mode)) {
                    // Format the directory names in blue
                    char message[1000000];
                    snprintf(message, sizeof(message), "\x1b[34m%s\x1b[0m\n", en->d_name);
                    send(client_sockid, message, strlen(message), 0);
                } else {
                    // Format the non-directory names in green
                    char message[1000000];
                    snprintf(message, sizeof(message), "\x1b[32m%s\x1b[0m\n", en->d_name);
                    send(client_sockid, message, strlen(message), 0);
                }
            } 
        }
      closedir(dr); //close all directory
     }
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

char* nm_ip = "127.0.0.1"; // Naming server IP

int nm_port = 5555; // Naming server port for ss to contact
struct sockaddr_in nm_server_addr;

int ss_port_ci = 4545; // ss port for client interactions
struct sockaddr_in ss_addr_ci;
int ss_sockid_ci;

void init_ss()
{
    strcpy(server.ss_ip,"127.0.0.1");
    server.port_nm = ss_port_nm;
    server.port_client = ss_port_ci;
    for(int i = 0 ; i < MAX_PATHS ; i++)
    {
        server.acc_paths[i] = (char*)malloc(sizeof(char)*MAX_PATH_LEN);
        server.acc_paths[i] = NULL;
    }
    // TO DO
    // 1. Similar to init_nm(), two seperate connections 1 for nm, 1 for client by ss_sockid_nm, ss_sockid_ci 

    ss_sockid_nm = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    ss_addr_nm.sin_family = AF_INET;
    ss_addr_nm.sin_port = htons(ss_port_nm);
    ss_addr_nm.sin_addr.s_addr = inet_addr(server.ss_ip);
    bind(ss_sockid_nm,(struct sockaddr*) &ss_addr_nm,sizeof(ss_addr_nm));
    listen(ss_sockid_nm,10);

    ss_sockid_ci = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    ss_addr_ci.sin_family = AF_INET;
    ss_addr_ci.sin_port = htons(ss_port_ci);
    ss_addr_ci.sin_addr.s_addr = inet_addr(server.ss_ip);
    bind(ss_sockid_ci,(struct sockaddr*) &ss_addr_ci, sizeof(ss_addr_ci));
    listen(ss_sockid_ci,10);
}


// Send struct ss to nm and recieve server id
void* connect_nm()
{
    // TO DO
    // 1. Connect to nm server via port_nm of server
    // 2. Check init_ss() in nm.c to do recv and send

    int nm_server_sockid = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_server_addr.sin_family = AF_INET;
    nm_server_addr.sin_port = htons(nm_port);
    nm_server_addr.sin_addr.s_addr = inet_addr(nm_ip);

    int return_connect = connect(nm_server_sockid,(struct sockaddr*) &ss_addr_nm, sizeof(ss_addr_nm));
    // The id received from server is stored in server_id declared above init_ss
    ssize_t bytes_received = recv(ss_sockid_nm,&server_id,sizeof(server_id),0);

    ssize_t bytes_sent = send(ss_sockid_nm,&server,sizeof(server),0);
    // ss server is struct

    
    // Close connection
    close(nm_server_sockid);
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
    cmd_by_nm cmd;
    nm_addr.sin_family = AF_INET;
    nm_addr.sin_port = htons(ss_port_nm);
    nm_addr.sin_addr.s_addr = inet_addr(nm_ip);
    int socket = accept(ss_sockid_nm,(struct sockaddr*)&nm_addr,&nm_addr_len);
    while(1)
    {
        // Recv struct cmd_by_nm also struct addr if cmd is copy
        // Sep function for create delete copy are to be written
        recv(ss_sockid_nm,(struct cmd_by_nm*)&cmd,sizeof(cmd),0);
        if (cmd.cmd==COPY) {
            struct sockaddr_in ss_addr_cp;      
            recv(ss_sockid_nm,&ss_addr_cp,sizeof(ss_addr_cp),0);
        }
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

