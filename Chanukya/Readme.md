**This contains about basic idea of project. (what is to be done in a specification).**

NFS -> network file system


## Naming server 
    -> handle communication between clients and storage servers.
    -> To provide client with information about specific storage server where requested file/folder resides
              
## Storage servers 
    -> responsible for physical storage and retrieval of files and folders

# OPERATIONS available for Clients are: 
**1. Writing a file/folder** : clients can create and update data within NFS. This should ensure that NFS remains a dynamic repository which means changes should be reflected in real time to all clients.
**2. Reading a file** : grants access to the information they seek.
**3. Deleting a file/folder** 
**4. Creating a file/folder**
**5. Listing all files/folders in a folder**

# Specifications: 
## I. INITIALIZATION (60 marks):
***a.initialise naming server:***
    This should handle communication between client and storage server. 
***b.initialise a storage server SS_1:***
    on initialising the SS_1 sends several vital details about it to naming server. It should send 4 things to naming server
    1. IP address: To facilitate communication and location tracking
    2. Port for NM Connection: Port for direct connection with naming server
    3.  Port for client connection: a seperate port for clients to interact with SS_1
    4. List of accessible paths: List of accessible file/ folder paths
***c. initialise SS_2 to SS_n:*** 
    Following same procedure as SS_1, Each server sends its details to naming server
***d. NM accepts client requests:*** Once all storage servers are initialised, naming server starts accepting requests from clients.

## II. ON STORAGE SERVERS{SS} (120 marks):
The storage server should have following functionalities.
***1. Adding new storage servers:***
    After initialising some storage servers initially, The naming server should have the capability of recieving connection from new storage servers dynamically at any point of execution.
***2. Commands issued by nm:***
    naming servers issue commands to storage servers including
    a. create an empty file or directory
    b. delete a file or directory
    c. copy files or directories from other storage servers provided the sufficient IP addresses.
***3. Client interactions:***
    Following functionalities are to be provided as per the client request
    a. Read a file
    b. Write a file
    c. Get size and permissions

## III. ON NAMING SERVER(30 marks):
***1. Storing storage server data:***
    naming server should store critical information provided by storage servers upon connection.
***2. Client Task feedback:***
    Upon completion of tasks initiated by clients, The naming server should send the outcome of those tasks to the clients themselves which includes **confirmation of task completion and error handling.**







