// JGD
#include "headers.h"

char* nm_ip = "127.0.0.1";

int nm_port_ss = 5555; // Naming server port for ss to contact
struct sockaddr_in nm_addr_ss;
int nm_sockid_ss;

int nm_port_ci = 5566; // Naming server port for client interactions
struct sockaddr_in nm_addr_ci;
int nm_sockid_ci;

int random_ss = 0; // To allocate random ss for creating new dir
struct TrieNode* p;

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
    send(socket_id,&f,sizeof(f),0);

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

void init_nm()
{
    nm_sockid_ss = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_addr_ss.sin_family = AF_INET;
    nm_addr_ss.sin_port = htons(nm_port_ss);
    nm_addr_ss.sin_addr.s_addr = inet_addr(nm_ip);
    bind(nm_sockid_ss,(struct sockaddr *)&nm_addr_ss,sizeof(nm_addr_ss));
    listen(nm_sockid_ss,10);

    nm_sockid_ci = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    nm_addr_ci.sin_family = AF_INET;
    nm_addr_ci.sin_port = htons(nm_port_ci);
    nm_addr_ci.sin_addr.s_addr = inet_addr(nm_ip);
    bind(nm_sockid_ci,(struct sockaddr *)&nm_addr_ci,sizeof(nm_addr_ci));
    listen(nm_sockid_ci,10);

    p = getNode();
    initializeCache();
}

ss storage_servers[100];

int ss_id = 0;        // Unique number to each ss (nm gives to ss)
int client_id = 0; // Unique number to each client (nm gives to ss) // Helpful when doing multiple clients

int get_cp_ss(cmd c)
{
    int cp_id;
    if(strcmp(c.cpy_f.path,".") == 0)
    {
        random_ss = (random_ss+1)%ss_id;
        // while ((random_ss+1)%ss_id != 1 /*EXIST*/ ){}
        cp_id = random_ss;
        insert(p,c.cpy_f.fileordir_name,cp_id);
        addEntry(c.cpy_f.fileordir_name,cp_id);
        return cp_id;
    }
    char path[1024];
    strcpy(path,c.cpy_f.path);

    int l = strlen(path);
    int end = 0;
    while(end < l && path[end] != '/') end++;
    end--;
    
    char root_dir[end+2];
    strncpy(root_dir, path, end + 1);
    root_dir[end + 1] = '\0';

    cp_id = retrieve_ssid(root_dir);
    if(cp_id == -1)
    {
        cp_id = get_ss(p,root_dir);
        addEntry(root_dir,cp_id);
        printf("Cache miss");
    }
    else
    {
        printf("Cache hit");
    }
    return cp_id;
}

int get_crct_ss(request r)
{
    int cmd_id;
    if(strcmp(r.f.path,".") == 0)
    {
        if(r.req == iCREATE || r.req == iCPY)
        {
            random_ss = (random_ss+1)%ss_id;
            // while ((random_ss+1)%ss_id != 1 /*EXIST*/ ){}
            cmd_id = random_ss;
            insert(p,r.f.fileordir_name,cmd_id);
            addEntry(r.f.fileordir_name,cmd_id);
        }
        else
        {
            cmd_id = retrieve_ssid(r.f.fileordir_name);
            if(cmd_id == -1) // Cache miss
            {
                cmd_id = get_ss(p,r.f.fileordir_name);
                addEntry(r.f.fileordir_name,cmd_id);
                printf("Cache miss");
            }
            else
            {
                printf("Cache hit");
            }
        }
        return cmd_id;
    }

    char path[1024];
    strcpy(path,r.f.path);

    int l = strlen(path);
    int end = 0;
    while(end < l && path[end] != '/') end++;
    end --;
    
    char root_dir[end+2];
    strncpy(root_dir, path, end + 1);
    root_dir[end + 1] = '\0';

    printf("root dir : %s\n",root_dir);

    cmd_id = retrieve_ssid(root_dir);
    if(cmd_id == -1)
    {
        cmd_id = get_ss(p,root_dir);
        addEntry(root_dir,cmd_id);
        printf("Cache miss");
    }
    else
    {
        printf("Cache hit");
    }
    return cmd_id;
}

void* nm_ss(void *ss_sockid);
void* look_for_ss()
{
    struct sockaddr_in ss_addr; // Temp var
    int *ss_sockid; // Temp var
    int ss_addr_len = sizeof(ss_addr);
    while(1)
    {
        ss_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *ss_sockid = accept(nm_sockid_ss,(struct sockaddr*)&ss_addr,&ss_addr_len);
        pthread_t accept_ss;
        pthread_create(&accept_ss,NULL,nm_ss,(void*)ss_sockid);
    } 
}

void issue_cmd(int ss_id,cmd cmd,int cp_ss_id);
void* nm_ss(void *ss_sockid)
{
    int sockid = *(int*)ss_sockid; // Use this for conversation
    free(ss_sockid);

    int check;
    ssize_t bytes_received = recv(sockid,&check,sizeof(check),0);
    
    if(check == -1)
    {
        ssize_t bytes_sent = send(sockid,&ss_id,sizeof(ss_id),0);
        check = ss_id;
        ss_id++;
    }
    
    ss SS_DETAILS;
    bytes_received = recv(sockid,&SS_DETAILS,sizeof(SS_DETAILS),0);

    printf("Data recv : %d %d\n",SS_DETAILS.port_client,SS_DETAILS.port_nm);

    memcpy(&storage_servers[check],&SS_DETAILS,sizeof(ss));

    if(check == 1)
    {
        cmd c;
        c.cp_port = storage_servers[check].port_ss;
        c.cmd = iCOPY;
        c.f.fileordir = 1;
        strcpy(c.f.path,".");
        strcpy(c.f.fileordir_name,".");
        c.cpy_f.fileordir = 1;
        strcpy(c.cpy_f.path,".");
        strcpy(c.cpy_f.fileordir_name,".");
        issue_cmd(0,c,check);
    }

    close(sockid);
}

void issue_cmd(int ss_id,cmd cmd,int cp_ss_id)
{
    printf("ids : %d %d\n",ss_id,cp_ss_id);
    int sockfd = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    struct sockaddr_in cmd_issue_addr;
    cmd_issue_addr.sin_family = AF_INET;
    printf("%d %d\n",ss_id,storage_servers[ss_id].port_nm);
    cmd_issue_addr.sin_port = htons(storage_servers[ss_id].port_nm);
    cmd_issue_addr.sin_addr.s_addr = inet_addr(nm_ip);

    // does ss_id+1 exists 

    int x = connect(sockfd,(struct sockaddr *) &cmd_issue_addr,sizeof(cmd_issue_addr));
    if(x == -1)
    {
        perror("connect");
    }
    if(send(sockfd,&cmd,sizeof(cmd),0) == -1)
    {
        perror("send");
        exit(1);
    }
    // if(cmd.cmd == iCOPY)
    // {
    //     // int port = storage_servers[cp_ss_id].port_ss;
    //     int port = 5;
    //     send(sockfd,&port,sizeof(port),0);
    //     printf("port : %d",port);
    // }
    // printf("cmd is %d\n",cmd.cmd);
    // if (cmd.cmd == 2) 
    // {
    //     // printf("hlooooo %d\n",storage_servers[cp_ss_id].port_ss);
    //     // printf("port0 : %d\n",storage_servers[cp_ss_id].port_ss);
    //     struct sockaddr_in ss_addr;
    //     ss_addr.sin_family = AF_INET;
    //     printf("port : %d",storage_servers[cp_ss_id].port_ss);
    //     ss_addr.sin_port = storage_servers[cp_ss_id].port_ss;
    //     ss_addr.sin_addr.s_addr = inet_addr(nm_ip); 
        
    //     if(send(sockfd,(struct sockaddr*)&ss_addr,sizeof(ss_addr),0)== -1)
    //     {
    //         perror("send");
    //         exit(1);
    //     }
    //     cpy c;
    //     if(send(sockfd,&c,sizeof(c),0)== -1)
    //     {
    //         perror("send");
    //         exit(1);
    //     }
    // }
    // printf("bye\n");
}

void* nm_cl(void *cl_sockid);
void* look_for_client()
{
    struct sockaddr_in cl_addr; // Temp var
    int *cl_sockid; // Temp var
    int cl_addr_len = sizeof(cl_addr);
    while(1)
    {
        cl_sockid = (int*)malloc(sizeof(int)); // Freed in thread init_ss.
        *cl_sockid = accept(nm_sockid_ci,(struct sockaddr*)&cl_addr,&cl_addr_len);
        pthread_t accept_ss;
        pthread_create(&accept_ss,NULL,nm_cl,(void*)cl_sockid);
    }
}

void* nm_cl(void *cl_sockid)
{
    int sockid = *(int*)cl_sockid; // Use this for conversation
    free(cl_sockid);

    int check;
    recv(sockid,&check,sizeof(check),0); 
    printf("c cl : %d\n",check) ;
    if(check == -1)
    {
        send(sockid,&client_id,sizeof(client_id),0);
        check = client_id;
        client_id++;
    }
    
    request r;
    ssize_t bytes_received = recv(sockid,&r,sizeof(r),0);
    printf("Data recv : %s\n",r.f.fileordir_name);

    int cmd_id = get_crct_ss(r);
    if(r.req == iCREATE || r.req == iDELETE || r.req == iCPY)
    {
        cmd c;

        if(r.req == iCREATE) c.cmd = iCRE;
        else if(r.req == iCPY) c.cmd = iCOPY;
        else c.cmd = iDEL;

        c.f = r.f;
        c.cpy_f = r.cpy_f;

        int cp_id = -1;

        if(r.req == iCPY)
        {
            cp_id = get_cp_ss(c);
            c.cp_port = storage_servers[cp_id].port_ss;
        }
        
        issue_cmd(cmd_id,c,cp_id);

        enum response res;
        res = DONE;
        ssize_t bytes_sent = send(sockid,&res,sizeof(res),0);
    }
    // else if(r.req == iCPY)
    // {
    //     // cmd c;
    //     // c.cmd = iCOPY;
    //     // issue_cmd(0,c,1);
    //     int cp_id = 1;
    //     cmd c;
    //     c.cmd = iCOPY;
    //     c.f = r.f;
    //     c.cpy_f = r.cpy_f;
    //     issue_cmd(cmd_id,c,1);
    // }
    else
    {
        enum response res;
        res = CONTACT_SERVER;
        int a = send(sockid,&res,sizeof(res),0);

        struct sockaddr_in ss_addr;
        ss_addr.sin_family = AF_INET;
        ss_addr.sin_port = storage_servers[cmd_id].port_client;
        a = send(sockid,&ss_addr,sizeof(ss_addr),0);
    }
    close(sockid);
}

int main()
{
    init_nm(); 

    pthread_t look_ss;
    pthread_create(&look_ss,NULL,look_for_ss,NULL);    

    pthread_t look_client;
    pthread_create(&look_client,NULL,look_for_client,NULL);

    pthread_join(look_ss,NULL);
    pthread_join(look_client,NULL);
}
