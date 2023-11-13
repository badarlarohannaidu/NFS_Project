// JGD

#include "headers.h"

char home[4096];
char dir[16];
char home_dir[4096];

int x;

int create_file(file f)
{
    char path[1024]; 
    snprintf(path, sizeof(path), "%s/%s/%s", home_dir,f.path, f.fileordir_name);
    printf("path : %s\n",path);
    
    if(f.fileordir == DIR){
        x = mkdir(path,0777);
        if(x == -1)
        {
            perror("mkdir");
        }
    }
    else if(f.fileordir == iFILE){
        int file_descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if(file_descriptor == -1)
        {
            perror("open");
        }
        close(file_descriptor);
    }
}

int delete_file(file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s/%s", home_dir,f.path, f.fileordir_name);
    printf("path : %s\n",path);


    if(f.fileordir == 1)
    {
        char command[256];
        snprintf(command, sizeof(command), "rm -r %s", path);
        int result = system(command);
    }
    else
    {
        if (remove(path) == 0) {
            return 0; // File deleted successfully
        } else {
            perror("Error deleting file");
            return 1; // You can use a more specific error code if needed
        }
    }
}

void iread(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s/%s", home_dir,f.path, f.fileordir_name);
    printf("path : %s\n",path);

    int fd;
    char buff[1000000];
    fd = open(path, O_RDONLY); /*Here I am opening the file according to their modes and permissions*/
    int k = lseek(fd, 0, SEEK_END);

    int m,n;
    /*I set the file pointer to the end of the file+1*/
    while (k >= 0)
    { 
        if(k < 1000000)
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
        if(n <= 0)
        {
           break;
        }
        else 
        {
            // printf("%s",buff);
            if (send(client_sockid, buff, m, 0) == -1) {
                perror("Perry the Platypus");
            }
        }
    }
    memset(buff, 0, sizeof(buff));
    strcpy(buff,"THE END");
    // printf("%s\n",buff);
    if (send(client_sockid, buff, strlen(buff), 0) == -1)
    {
        perror("Perry the Platypus");
    }
    close(fd);
}

int server_id;
ss server;

char* nm_ip = "127.0.0.1"; // Naming server IP
int nm_port = 5555; // Naming server port for ss to contact
struct sockaddr_in nm_addr;

int ss_port_nm;       // = 5454; // ss port for ss to contact
struct sockaddr_in ss_addr_nm;
int ss_sockid_nm;

int ss_port_ci ;       //= 4545; // ss port for client interactions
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
    bind(ss_sockid_ci,(struct sockaddr*) &ss_addr_ci,sizeof(ss_addr_ci));
    listen(ss_sockid_ci,10);

    getcwd(home,sizeof(home));
}

void* connect_nm()
{
    int nm_sockid = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_addr.sin_family = AF_INET;
    nm_addr.sin_port = htons(nm_port);
    nm_addr.sin_addr.s_addr = inet_addr(nm_ip);

    int return_connect = connect(nm_sockid,(struct sockaddr*) &nm_addr, sizeof(nm_addr));

    ssize_t bytes_received = recv(nm_sockid,&server_id,sizeof(server_id),0);
    printf("Served id : %d \n",server_id);

    ssize_t bytes_sent = send(nm_sockid,&server,sizeof(server),0);
    close(nm_sockid);

    snprintf(dir, sizeof(dir), "SS%d", server_id);
    mkdir(dir,0777);
    snprintf(home_dir,sizeof(home_dir),"%s/%s",home,dir);
    chdir(home_dir);
}

void* nm_serve(void* nm_socket)
{
    int socket = *(int*)nm_socket; // Use this for conversation
    free(nm_socket);

    cmd cmd;
    if(recv(socket,(struct cmd*)&cmd,sizeof(cmd),0) == -1)
    {
        perror("recv");
    }
    if(cmd.cmd == iCRE)
    {
        create_file(cmd.f);
    }
    else if(cmd.cmd == iDEL)
    {
        delete_file(cmd.f);
    }
    printf("reced from nm: %s\n",cmd.f.fileordir_name);
    if (cmd.cmd == iCOPY) 
    {
        struct sockaddr_in ss_addr_cp;      
        if(recv(socket,&ss_addr_cp,sizeof(ss_addr_cp),0) == -1)
        {
            perror("recv");
        }
        printf("recved from nm: %d",ss_addr_cp.sin_port);
    }
}

void* nm_command()
{
    struct sockaddr_in nm_addr; // Temp var
    int nm_addr_len = sizeof(nm_addr);
    int* nm_socket;
    while(1)
    {
        nm_socket = (int*)malloc(sizeof(int));
        *nm_socket = accept(ss_sockid_nm,(struct sockaddr*)&nm_addr,&nm_addr_len);
        pthread_t nm_cmd;
        pthread_create(&nm_cmd,NULL,nm_serve,(void*)nm_socket);
    }
}

void* serve_client(void *cl_sockid)
{
    int socket = *(int*)cl_sockid; // Use this for conversation
    free(cl_sockid);

    request r;
    if(recv(socket,&r,sizeof(r),0) == -1)
    {
        perror("recv");
    }
    printf("reced from cl: %s\n",r.f.fileordir_name);

    if(r.req == iREAD)
    {
        iread(socket,r.f);
    }

    enum response res;  
    send(socket,&res,sizeof(res),0); 
    close(socket);
}

void* connect_client()
{
    struct sockaddr_in cl_addr; // Temp var
    int *cl_sockid; // Temp var
    int cl_addr_len = sizeof(cl_addr);
    while(1)
    {
        cl_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *cl_sockid = accept(ss_sockid_ci,(struct sockaddr*)&cl_addr,&cl_addr_len);
        pthread_t accept_client;
        pthread_create(&accept_client,NULL,serve_client,(void*)cl_sockid);
    }
}

int main()
{
    scanf("%d %d",&ss_port_nm,&ss_port_ci);
    init_ss();

    pthread_t nm_connect;
    pthread_create(&nm_connect,NULL,connect_nm,NULL);

    pthread_t client_connect;
    pthread_create(&client_connect,NULL,connect_client,NULL);

    pthread_t nm_cmd;
    pthread_create(&nm_cmd,NULL,nm_command,NULL);

    pthread_join(nm_connect,NULL);
    pthread_join(nm_cmd,NULL);
}