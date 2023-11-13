// JGD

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

#define MAX_PATH_LEN 32
#define MAX_PATHS 128

enum FILEORDIR
{
    iFILE,
    DIR
};

enum req
{
    iREAD,
    iWRITE,
    GET_PERM,
    LS,
    iCREATE,
    iDELETE
};

enum CMD
{
    iCRE,
    iDEL,
    iCOPY
};

enum response
{
    DONE,
    CONTACT_SERVER
};

typedef struct
{
    char path[1024];
    enum FILEORDIR fileordir;
    char fileordir_name[128];
}file;

typedef struct
{
    enum req req;
    // char path[1024]; // Exl file/dir name to operate on . Ex: if a/b/c.txt is needed path is a/b
    // enum FILEORDIR fileordir;
    // char fileordir_name[128];
    file f;
}request;

typedef struct
{
    enum CMD cmd;
    // char path[1024]; // Exl file/dir name to operate on . Ex: if a/b/c.txt is needed path is a/b
    // enum FILEORDIR fileordir;
    // char fileordir_name[128];
    file f;
}cmd;

typedef struct{
    char* ss_ip; // IP address of ss
    int port_nm; // Port for NM Connection
    int port_client; // Port for Client Connection
    char* acc_paths[MAX_PATHS]; // Accesable paths by SS
}ss;


