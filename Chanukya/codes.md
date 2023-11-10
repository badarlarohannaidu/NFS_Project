**This contains explanation of codes that were done in order to avoid confusion**

# Explanation of Naming server code: 

**1. struct ss:**
    This struct contains necessary details about storage server that were sent to naming server while initialising.
**2. init_nm function:**
    this initialises 2 sockets one for connection with storage server and other for connection with client.
**3. issue_cmd function:** 
    This issues the command to storage servers about create, delete or copy. If the command is copy from cmd_by_nm enum, then copy the necessary information to server cp_ss_id.
**4. init_ss function:**
    This function recieves the critical information sent by ss while connecting to nm and store them in storage_servers array of structs.
**5.look_for_ss function:**
    This continuously listens for incoming connections from storage servers on nm_server_sockid socket. This function also manage communication with ss in parallel using threads. 
**6. serve_client function:**
**7.look_for_client function:**
    This continuously listens for client connections on nm_server_sockid socket and creates a new thread for each accepted client connection. This enables naming server to handle multiple client connections concurrently. 

# Explanation for Storage server code:

**1. init_ss function:**
    This initialises storage server with required details and connections with naming server and client
**2. connect_nm function:**
    This connects ss to nm and send the critical information which was recieved by nm in init_ss() function of namin_server.c
**3. serve_client function:**
**4. look_for_client function:**
    This continuously listens for incoming connections from clients on ss_sockid_ci. when client comes, it is connected and handled concurrently. 
**5. nm_command function:**
    Through this function, storage server gets create or delete or copy files command from naming server. 
