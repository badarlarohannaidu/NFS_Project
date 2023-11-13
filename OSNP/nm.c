// JGD
#include "headers.h"


char* nm_ip = "127.0.0.1";

int nm_port_ss = 5555; // Naming server port for ss to contact
struct sockaddr_in nm_addr_ss;
int nm_sockid_ss;

int nm_port_ci = 5566; // Naming server port for client interactions
struct sockaddr_in nm_addr_ci;
int nm_sockid_ci;

// Intializes nm as server 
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
}

ss storage_servers[100];

int ss_id = 0;        // Unique number to each ss (nm gives to ss)
int client_id = 0; // Unique number to each client (nm gives to ss) // Helpful when doing multiple clients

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
    
    ssize_t bytes_sent = send(sockid,&ss_id,sizeof(ss_id),0);
    
    ss SS_DETAILS;
    ssize_t bytes_received = recv(sockid,&SS_DETAILS,sizeof(SS_DETAILS),0);

    printf("Data recv : %d %d\n",SS_DETAILS.port_client,SS_DETAILS.port_nm);

    memcpy(&storage_servers[ss_id],&SS_DETAILS,sizeof(ss));

    ss_id++;

    close(sockid);
}

void issue_cmd(int ss_id,cmd cmd,int cp_ss_id)
{
    int sockfd = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
    struct sockaddr_in cmd_issue_addr;
    cmd_issue_addr.sin_family = AF_INET;
    cmd_issue_addr.sin_port = htons(storage_servers[ss_id].port_nm);
    cmd_issue_addr.sin_addr.s_addr = inet_addr(nm_ip);

    // does ss_id+1 exists 

    connect(sockfd,(struct sockaddr *) &cmd_issue_addr,sizeof(cmd_issue_addr));
    if(send(sockfd,&cmd,sizeof(cmd),0) == -1)
    {
        perror("send");
        exit(1);
    }

    if (cmd.cmd == iCOPY) 
    {
        struct sockaddr_in ss_addr;
        ss_addr.sin_family = AF_INET;
        ss_addr.sin_port = storage_servers[cp_ss_id].port_nm;
        ss_addr.sin_addr.s_addr = inet_addr(nm_ip); 
        
        if(send(sockfd,(struct sockaddr*)&ss_addr,sizeof(ss_addr),0)== -1)
        {
            perror("send");
            exit(1);
        }
    }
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

    request r;
    ssize_t bytes_received = recv(sockid,&r,sizeof(r),0);
    printf("Data recv : %s\n",r.f.fileordir_name);


    if(r.req == iCREATE || r.req == iDELETE)
    {
        cmd c;
        if(r.req == iCREATE) c.cmd = iCRE;
        else c.cmd = iDEL;
        // c.fileordir = r.fileordir;
        // strcpy(c.fileordir_name,r.fileordir_name);
        // strcpy(c.path,r.path);
        c.f = r.f;

        // search for crct ss and get ss_id
        int ss_id = 0;
        issue_cmd(0,c,-1);

        enum response res;
        res = DONE;
        ssize_t bytes_sent = send(sockid,&res,sizeof(res),0);
    }
    else
    {
        enum response res;
        res = CONTACT_SERVER;
        int a = send(sockid,&res,sizeof(res),0);
        if(a == -1)
        {
            perror("send res");
            return NULL;
        }

        // search for crct ss and get ss_id
        int ss_id = 0;

        struct sockaddr_in ss_addr;
        ss_addr.sin_family = AF_INET;
        ss_addr.sin_port = storage_servers[ss_id].port_client;
        // ss_addr.sin_addr.s_addr = inet_addr(storage_servers[ss_id].ss_ip);
        a = send(sockid,&ss_addr,sizeof(ss_addr),0);
        if(a == -1)
        {
            perror("send addr");
            return NULL;
        }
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