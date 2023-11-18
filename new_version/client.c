// Client

#include "headers.h"

char* nm_ip = "127.0.0.1";

int client_id = -1;

request r;

void take_input()
{
    int i;
    printf("Enter req : "); // enum req
    scanf("%d",&i);
    r.req = i;

    printf("Enter path : ");
    scanf("%s",r.f.path);

    printf("Enter file or dir :");
    scanf("%d",&i);
    r.f.fileordir = i;
    if(r.f.fileordir == iFILE)
    {
        printf("Enter name of file : ");
    }
    else
    {
        printf("Enter name of dir :");
    }
    scanf("%s",r.f.fileordir_name);

    if(r.req == iCPY)
    {
        printf("Enter path : ");
        scanf("%s",r.cpy_f.path);

        printf("Enter file or dir :");
        scanf("%d",&i);
        r.cpy_f.fileordir = i;
        if(r.cpy_f.fileordir == iFILE)
        {
            printf("Enter name of file : ");
        }
        else
        {
            printf("Enter name of dir :");
        }
        scanf("%s",r.cpy_f.fileordir_name);
    }
}


void req_ss(struct sockaddr_in ss_addr)
{
    int client_sockid_tmp = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP); // tmp to contact to ss
    ss_addr.sin_addr.s_addr = inet_addr(nm_ip);
    int port = ss_addr.sin_port;
    ss_addr.sin_port = htons(port);
    int x = connect(client_sockid_tmp,(struct sockaddr*)&ss_addr,sizeof(ss_addr));
    if(x == -1)
    {
        perror("connect");
    }
    send(client_sockid_tmp,&r,sizeof(request),0);
    if(r.req == iREAD)
    {
        char buff[1000000];
        memset(buff, 0, sizeof(buff));
        while(strcmp(buff,"THE END") != 0)
        {
            memset(buff, 0, sizeof(buff));
            recv(client_sockid_tmp,buff,sizeof(buff),0);
            printf("%s",buff);
        }
    }
    if(r.req == iWRITE)
    {
        char buff[1000000];
        printf("what to write to file : ");
        scanf("%s",buff);
        send(client_sockid_tmp,buff,strlen(buff),0);
    }
    if(r.req == GET_PERM)
    {
        char buff[1000000];
        recv(client_sockid_tmp,buff,sizeof(buff),0);
        printf("%s\n",buff);
    }
    if(r.req == LS)
    {
        char buff[1000000];
        memset(buff, 0, sizeof(buff));
        while(strcmp(buff,"THE END") != 0)
        {
            memset(buff, 0, sizeof(buff));
            recv(client_sockid_tmp,buff,sizeof(buff),0);
            printf("%s",buff);
        }
    }
    enum response response;
    recv(client_sockid_tmp,&response,sizeof(enum response),0);
    close(client_sockid_tmp);
}

int main()
{
    // Connect to NM

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(5566);
    server_addr.sin_addr.s_addr = inet_addr(nm_ip);

    while(1)
    {
        take_input();

        int client_sockid = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);
        connect(client_sockid,(struct sockaddr*)&server_addr,sizeof(server_addr));

        send(client_sockid,&client_id,sizeof(client_id),0);
        printf("%d\n",client_id);
        if(client_id == -1)
        {
            recv(client_sockid,&client_id,sizeof(client_id),0);
            printf("client id : %d \n",client_id);
        }

        send(client_sockid,&r,sizeof(request),0);

        enum response response;
        int a = recv(client_sockid,&response,sizeof(enum response),0);

        printf("res : %d\n",response);

        if(response == CONTACT_SERVER)
        {
            struct sockaddr_in ss_addr;
            a = recv(client_sockid,&ss_addr,sizeof(struct sockaddr_in),0);
            printf("port : %d\n",ss_addr.sin_port);
            req_ss(ss_addr);
        }
    }
} 