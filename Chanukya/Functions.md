**This contains the list of functions present in each file**
**This will avoid confusion in finding for the function**

# Functions present in storage_server.c
1. void iread(int client_sockid,file f)
2. void iwrite(int client_sockid,file f,char* buff)
3. void size_and_permissions(int client_sockid,file f)
4. int create_file(file f)
5. int delete_file(file f)
6. void ilist (int client_sockid,file f)
7. void init_ss()
8. void* connect_nm()
9. void* serve_client(void *client_sockid)
10. void* look_for_client()
11. void* nm_command()

# Functions present in naming_server.c
1. void init_nm()
2. void issue_cmd(int ss_id,cmd_by_nm cmd,int cp_ss_id)
3. void* init_ss(void *ss_sockid)
4. void* look_for_ss()
5. void* serve_client(void *client_sockid)
6. void* look_for_client()

# Tasks that were given to me:
1. serve_client in nm.c     DOING
2. issue_cmd in nm.c        DONE, NOT RECHECKED
3. init_ss in nm.c          DONE, NOT RECHECKED
4. connect_nm in ss.c       DONE, NOT RECHECKED
5. init_ss in ss.c          DONE, NOT RECHECKED
6. nm_command in ss.c       DONE, NOT RECHECKED
8. serve_client in ss.c     DOING


