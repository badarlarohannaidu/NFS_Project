// Client

#include "headers.h"

request r;

take_input()
{
    printf("Enter req : "); // enum req
    scanf("%d",&r.req);
    printf("Enter path : ");
    scanf("%s",r.path);
    printf("Enter file or dir :");
    scanf("%d",r.fileordir);
    if(r.fileordir == FILE)
    {
        printf("Enter name of file : ");
    }
    else
    {
        printf("Enter name of dir :");
    }
    scanf("%s",r.fileordir_name);
}


void req_ss(struct sockaddr_in ss_addr)
{
    int client_sockid_tmp = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP); // tmp to contact to ss
    connect(client_sockid_tmp,(struct sockaddr*)&ss_addr,sizeof(ss_addr));
    send(client_sockid_tmp,&r,sizeof(request),0);
    enum response response;
    recv(client_sockid_tmp,&response,sizeof(enum response),0);
    close(client_sockid_tmp);
}

int main()
{
    // Connect to NM

    int client_sockid = socket(PF_INET,SOCK_STREAM,IPPROTO_TCP);

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8080);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    connect(client_sockid,(struct sockaddr*)&server_addr,sizeof(server_addr));

    while(1)
    {
        take_input();
        send(client_sockid,&r,sizeof(request),0);

        enum response response;
        recv(client_sockid,response,sizeof(enum response),0);

        if(response == CONTACT_SERVER)
        {
            struct sockaddr_in ss_addr;
            recv(client_sockid,&ss_addr,sizeof(struct sockaddr_in),0);
        }
    }
}