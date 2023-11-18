#include "headers.h"

char home_dir[1024];

void iwrite()
{
    char path[1024]; // Use this
    snprintf(path, strlen(path), "%s/SS0/x.txt", home_dir);
    // Write buff to file

    char buff[1000];
    scanf("%s",buff);

    int fd;
    fd = open(path, O_WRONLY); /*Here I am opening the file according to their modes and permissions*/
    // int k = lseek(fd, 0, SEEK_END);
    if(write(fd, buff, sizeof(buff))>=0){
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


int main()
{
    getcwd(home_dir,sizeof(home_dir));
    iwrite();
}