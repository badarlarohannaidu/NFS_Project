// JGD

#include "headers.h"

char home[4096];
char dir[16];
char home_dir[4096];

char* ss_ip = "127.0.0.1"; 

int x;

int create_file(file f)
{
    char path[1024]; 
    snprintf(path, sizeof(path), "%s/%s/%s", home_dir,f.path, f.fileordir_name);
    printf("path : %s\n",path);
    
    if(f.fileordir == iDIR){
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

int fake;
void send_dir(int socket_id,const char *srcDir, const char *destDir);
void copy_file(cmd c)
{
    printf("port : %d\n",c.cp_port);
    printf("name : %s\n",c.cpy_f.fileordir_name);

    struct sockaddr_in cp_ss_addr;
    cp_ss_addr.sin_family = AF_INET;
    cp_ss_addr.sin_port = htons(c.cp_port);
    cp_ss_addr.sin_addr.s_addr = inet_addr(ss_ip);

    int tmp_sock = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    connect(tmp_sock,(struct sockaddr*)&cp_ss_addr,sizeof(cp_ss_addr));

    char srcDir[4096];
    char destDir[4096];
    strcpy(destDir,c.cpy_f.fileordir_name);

    snprintf(srcDir, sizeof(srcDir), "%s/%s/%s", home_dir,c.f.path, c.f.fileordir_name);
    printf("srcDir : %s\n",srcDir);

    send_dir(tmp_sock,srcDir,destDir);

    file f;
    strcpy(f.path,"DONE");
    send(tmp_sock,&f,sizeof(f),0);

    close(tmp_sock);
}

void send_dir(int socket_id,const char *srcDir, const char *destDir)
{
    DIR *dir;
    struct dirent *entry;
    struct stat statBuffer;
    char srcPath[PATH_MAX];
    char destPath[PATH_MAX];

    if((dir = opendir(srcDir)) == NULL) {
        perror("Error opening source directory");
        exit(EXIT_FAILURE);
    }

    file f;
    f.fileordir = 1;
    strcpy(f.path,destDir);
    printf("dest : %s\n",destDir);
    if(send(socket_id,&f,sizeof(f),0) == -1)
    {
        perror("send");
    }
    while ((entry = readdir(dir)) != NULL) 
    {
        if(strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) 
        {
            snprintf(srcPath, PATH_MAX, "%s/%s", srcDir, entry->d_name);
            snprintf(destPath, PATH_MAX, "%s/%s", destDir, entry->d_name);
            if (stat(srcPath, &statBuffer) == 0) 
            {
                if (S_ISDIR(statBuffer.st_mode)) {
                    send_dir(socket_id,srcPath,destPath);
                } else {
                    // copyFile(srcPath,destPath);
                    file tmp_f;
                    tmp_f.fileordir = 0;
                    strcpy(tmp_f.path,destPath);
                    send(socket_id,&tmp_f,sizeof(tmp_f),0);
                }
            } else {
                perror("Error getting file information");
                exit(EXIT_FAILURE);
            }
        }
    }
    closedir(dir);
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
    if(send(client_sockid, buff, strlen(buff), 0) == -1)
    {
        perror("Perry the Platypus");
    }
    close(fd);
}

void iwrite(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s/%s", home_dir,f.path, f.fileordir_name);
    // Write buff to file
    char buff[1000000];
    recv(client_sockid,buff,sizeof(buff),0);
    printf("to write : %s\n",buff);

    int fd;
    fd = open(path, O_WRONLY); /*Here I am opening the file according to their modes and permissions*/
    printf("fd is : %d\n",fd);

    // int k = lseek(fd, 0, SEEK_END);
    if(write(fd, buff, strlen(buff))>=0){
        // char buff2[20];
        // strcpy(buff2,"Success");
        // send(client_sockid, buff, sizeof(buff), 0);
    }
    else
    {
        perror("write");
    }
    close(fd);
}

void copyFile(const char *srcPath, const char *destPath)
{
    FILE *source, *destination;
    char ch;

    source = fopen(srcPath, "rb");

    if (source == NULL) {
        perror("Error opening source file");
        exit(EXIT_FAILURE);
    }

    destination = fopen(destPath, "wb");

    if (destination == NULL) {
        fclose(source);
        perror("Error opening destination file");
        exit(EXIT_FAILURE);
    }

    while ((ch = fgetc(source)) != EOF) {
        fputc(ch, destination);
    }

    fclose(source);
    fclose(destination);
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

void copyDirectory(const char *srcDir, const char *destDir) 
{
    DIR *dir;
    struct dirent *entry;
    struct stat statBuffer;
    char srcPath[PATH_MAX];
    char destPath[PATH_MAX];

    if ((dir = opendir(srcDir)) == NULL) {
        perror("Error opening source directory");
        exit(EXIT_FAILURE);
    }

    if (mkdir(destDir, 0777) == -1) {
        perror("Error creating destination directory");
        exit(EXIT_FAILURE);
    }

    while ((entry = readdir(dir)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) 
        {
            snprintf(srcPath, PATH_MAX, "%s/%s", srcDir, entry->d_name);
            snprintf(destPath, PATH_MAX, "%s/%s", destDir, entry->d_name);

            if (stat(srcPath, &statBuffer) == 0) 
            {
                if (S_ISDIR(statBuffer.st_mode)) {
                    copyDirectory(srcPath, destPath);
                } else {
                    copyFile(srcPath, destPath);
                }
            } else {
                perror("Error getting file information");
                exit(EXIT_FAILURE);
            }
        }
    }
    closedir(dir);
}

void size_and_permissions(int client_sockid,file f)
{
    char path[1024]; // Use this
    snprintf(path, sizeof(path), "%s/%s/%s", home_dir,f.path, f.fileordir_name);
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
    char buff[1024];
    memset(buff, 0, sizeof(buff));
    strcpy(buff,"THE END");
    // printf("%s\n",buff);
    if(send(client_sockid, buff, strlen(buff), 0) == -1)
    {
        perror("Perry the Platypus");
    }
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

int ss_port_ss ;       //= 4545; // ss port for ss interactions
struct sockaddr_in ss_addr_ss;
int ss_sockid_ss;

void init_ss()
{
    server.ss_ip = "127.0.0.1";

    server.port_nm = ss_port_nm;
    server.port_client = ss_port_ci;
    server.port_ss = ss_port_ss;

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

    ss_sockid_ss = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    ss_addr_ss.sin_family = AF_INET;
    ss_addr_ss.sin_port = htons(ss_port_ss);
    ss_addr_ss.sin_addr.s_addr = inet_addr(server.ss_ip);
    bind(ss_sockid_ss,(struct sockaddr*) &ss_addr_ss,sizeof(ss_addr_ss));
    listen(ss_sockid_ss,10);

    getcwd(home,sizeof(home));
}

void* connect_nm()
{
    int nm_sockid = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_addr.sin_family = AF_INET;
    nm_addr.sin_port = htons(nm_port);
    nm_addr.sin_addr.s_addr = inet_addr(nm_ip);

    int return_connect = connect(nm_sockid,(struct sockaddr*) &nm_addr, sizeof(nm_addr));

    ssize_t bytes_sent = send(nm_sockid,&server_id,sizeof(server_id),0);
    if(server_id == -1)
    {
        ssize_t bytes_received = recv(nm_sockid,&server_id,sizeof(server_id),0);
        printf("Served id : %d \n",server_id);
    }

    bytes_sent = send(nm_sockid,&server,sizeof(server),0);
    close(nm_sockid);

    snprintf(dir, sizeof(dir), "SS%d", server_id);
    mkdir(dir,0777);
    snprintf(home_dir,sizeof(home_dir),"%s/%s",home,dir);
    chdir(home_dir);
}

void* nm_serve(void* nm_socket)
{
    int isocket = *(int*)nm_socket; // Use this for conversation
    free(nm_socket);

    cmd cmd;
    if(recv(isocket,(struct cmd*)&cmd,sizeof(cmd),0) == -1)
    {
        perror("recv");
    }
    printf("cmd : %s",cmd.f.path);
    if(cmd.cmd == iCRE)
    {
        create_file(cmd.f);
    }
    else if(cmd.cmd == iDEL)
    {
        delete_file(cmd.f);
    }
    else if(cmd.cmd == iCOPY)
    {
        // create_file(cmd.f);
        copy_file(cmd);
        // int port;
        // recv(isocket,&port,sizeof(port),0);
        // printf("port : %d",port);
    }

    // printf("reced from nm: %d\n",cmd.cmd);
    // printf("hloo0\n");
    // if(cmd.cmd == 2) 
    // {
    //     printf("hloo");
    //     struct sockaddr_in ss_addr_cp;      
    //     if(recv(isocket,&ss_addr_cp,sizeof(ss_addr_cp),0) == -1)
    //     {
    //         perror("recv");
    //     }
    //     printf("hloo1");
    //     cpy c;
    //     if(recv(isocket,&c,sizeof(c),0) == -1)
    //     {
    //         perror("recvv: ");
    //     }
    //     printf("recved from nm: %d",ss_addr_cp.sin_port);

    //     int ss_sockid_tmp = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP); // tmp to contact to ss
    //     ss_addr_cp.sin_addr.s_addr = inet_addr(nm_ip);
    //     int port = ss_addr_cp.sin_port;
    //     ss_addr_cp.sin_port = htons(port);
    //     int x = connect(ss_sockid_tmp,(struct sockaddr*)&ss_addr_cp,sizeof(ss_addr_cp));

    //     cpy c;
    //     strcpy(c.dest.fileordir_name,"sucess");
    //     send(ss_sockid_tmp,&c,sizeof(c),0);

    //     enum response res; 
    //     recv(ss_sockid_tmp,&res,sizeof(res),0);
    //     fflush(stdout);
    //     printf("from ss: ");
    //     fflush(stdout);
    // }
    // printf("bye\n");
    // printf("bye\n");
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
    else if(r.req == iWRITE)
    {
        iwrite(socket,r.f);
    }
    else if(r.req == GET_PERM)
    {
        size_and_permissions(socket,r.f);
    }
    else if(r.req == LS)
    {
        ilist(socket,r.f);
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

void* ss_ss(void *ss_sockid)
{
    int socket = *(int*)ss_sockid; // Use this for conversation
    free(ss_sockid);

    file f;
    // recv(socket,&f,sizeof(f),0);
    // printf("dest path : %s",f.path);

    // cmd c;
    // recv(socket,&c,sizeof(c),0);
    // printf("cmd : %s\n",c.cpy_f.fileordir_name);
    while(1)
    {
        recv(socket,&f,sizeof(f),0);
        printf("dest path : %s\n",f.path);
        if(strcmp(f.path,"DONE") == 0)
        {
            break;
        }
        char path[1024]; 
        snprintf(path, sizeof(path), "%s/%s", home_dir,f.path);
        printf("path : %s\n",path);
        if(f.fileordir == 1 && strcmp(f.fileordir_name,".") != 0)
        mkdir(path,0777);
        else if(f.fileordir == 0)
        {
            int file_descriptor = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if(file_descriptor == -1)
            {
                perror("open");
            }
            close(file_descriptor);   
        }
    }

    close(socket);
}

void* connect_ss()
{
    struct sockaddr_in ss_addr; // Temp var
    int *ss_sockid; // Temp var
    int ss_addr_len = sizeof(ss_addr);
    while(1)
    {
        ss_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *ss_sockid = accept(ss_sockid_ss,(struct sockaddr*)&ss_addr,&ss_addr_len);
        pthread_t accept_ss;
        pthread_create(&accept_ss,NULL,ss_ss,(void*)ss_sockid);
    }
}

int main()
{
    printf("Enter 3 ports : ");
    scanf("%d %d %d",&ss_port_nm,&ss_port_ci,&ss_port_ss);
    printf("Enter ss_id : ");
    scanf("%d",&server_id);
    init_ss();

    pthread_t nm_connect;
    pthread_create(&nm_connect,NULL,connect_nm,NULL);

    pthread_t client_connect;
    pthread_create(&client_connect,NULL,connect_client,NULL);

    pthread_t ss_connect;
    pthread_create(&ss_connect,NULL,connect_ss,NULL);

    pthread_t nm_cmd;
    pthread_create(&nm_cmd,NULL,nm_command,NULL);

    pthread_join(nm_connect,NULL);
    pthread_join(nm_cmd,NULL);
}