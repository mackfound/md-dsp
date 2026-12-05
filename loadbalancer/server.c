// server.c
// standard socket server
// acts as 1 of 2 WENs that receives notification of quit from another WEN

// header file
#include "msg.h"

ssize_t find_member(const uint32_t *members, size_t count, uint32_t id);

int main() {

    // client list
    uint32_t members[MAX_WENS] = { SERVER_ID, CLIENT_ID, IDLE_ID };
    size_t memberCount = 3;

    // print membership (servers (leader wen), clients (quitters), and idle) list to console
    printf("membership list:\n");
    for (size_t i=0; i<memberCount; i++) {
        printf("%u ", members[i]);
    }
    printf("\n");

    int opt = 1;
    
    // IPv4 address structure
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK),
        .sin_port = htons(PORT)
    };

    // communication endpoint
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { 
        perror("socket"); exit(EXIT_FAILURE); 
    }

    // attach socket to address and port
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) { 
        perror("setsockopt"); exit(EXIT_FAILURE); 
    }
    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) { 
        perror("bind"); exit(EXIT_FAILURE); 
    }

    // mark socket passive to listen for connection requests (3)
    if (listen(server_fd, 3) < 0) { 
        perror("listen"); exit(EXIT_FAILURE); 
    }
    
    // block and wait for client connection
    int client_fd = accept(server_fd, NULL, NULL);
    if (client_fd < 0) { 
        perror("accept"); exit(EXIT_FAILURE); 
    }

    // msg header format received from quitter
    struct msg_header q_header = { 0 };
    // msg payload format received from quitter
    struct quit_payload q_payload = { 0 };

    // init msg header for receiver
    struct msg_header r_header = { 0 };
    // init msg payload for receiver
    struct ack_payload r_payload = { 0 };

    // read incoming bytes from client into buffer 
    // long types that avoid int type comparison warnings
    size_t readbytes = 0;
    ssize_t n;

    // while number of readbytes is less than the size of msg
    while (readbytes < sizeof(q_header)) {
        
        // read in additional bytes leftover (using char pointer to start of msg struct offset with total number of bytes read) from last read and add to total count
        n = read(client_fd, (char*)&q_header+readbytes, sizeof(q_header)-readbytes);

        // check for byte read error or eof    
        if (n < 0) {
            perror("read"); exit(EXIT_FAILURE); 
        } else if (n==0) {
            fprintf(stderr, "peer [enclave] closed early\n"); exit(EXIT_FAILURE);
        }

        // increment total number of bytes read by amount read in this iteration
        readbytes += n;
    }

    // idx of quit msg sender
    ssize_t idx = find_member(members, memberCount, q_header.sender);
    
    // switch msg type (attempt to quit or unrecognized msg)
    switch (q_header.msg_type) {
        case MSG_QUIT: {
            // check len first
            if (q_header.len != sizeof(q_payload)) {
                fprintf(stderr, "bad len\n");
                r_payload.status = STATUS_BAD_LEN;
            } else {
                // then check membership
                if (idx==-1) {
                    fprintf(stderr, "member id not found\n");
                    r_payload.status = STATUS_NOT_MEMBER;
                } else {
                    // read in payload after verifying 
                    // while number of readbytes is less than the size of msg
                    readbytes = 0;
                    while (readbytes < sizeof(q_payload)) {
                
                        // read in additional bytes leftover (using char pointer to start of msg struct offset with total number of bytes read) from last read and add to total count
                        n = read(client_fd, (char*)&q_payload+readbytes, sizeof(q_payload)-readbytes);

                        // check for byte read error or eof    
                        if (n < 0) {
                            perror("read"); exit(EXIT_FAILURE); 
                        } else if (n==0) {
                            fprintf(stderr, "peer [enclave] closed early\n"); exit(EXIT_FAILURE);
 
                        }

                        // increment total number of bytes read by amount read in this iteration
                        readbytes += n;
                    }

                    // all checks pass
                    r_payload.status = STATUS_OK; 
                    
                    // after all checks (if msg_quit, if idx found, if len valid, if payload reads correctly (i.e., r_payload.status==STATUS_OK after everything)
                    if (r_payload.status == STATUS_OK) {
                        memberCount--; // decrement number of members
                        printf("type:%u sender:%u len:%u reason:%u\n", q_header.msg_type, q_header.sender, q_header.len, q_payload.reason); // log to console
                        
                        // edit membership list
                        for (size_t i=idx; i<memberCount; i++) {
                            members[i]=members[i+1];
                        }
                    }
                }
            }

            break;
        }
        default:
            fprintf(stderr, "msg not recognized\n");
            r_payload.status = STATUS_BAD_TYPE;
    }
    
    // print membership (servers (leader wen), clients (quitters), and idle) list to console
    printf("membership list:\n");
    for (size_t i=0; i<memberCount; i++) {
        printf("%u ", members[i]);
    }
    printf("\n");

    // fill in ack struct
    r_header.msg_type = MSG_ACK;
    r_header.sender = SERVER_ID; 
    r_header.len = sizeof(r_payload);

    // send receiver ack header and payload to quitter
    if (send(client_fd, &r_header, sizeof(r_header), MSG_NOSIGNAL) < 0) { 
        perror("send"); exit(EXIT_FAILURE); 
    };
    if (send(client_fd, &r_payload, sizeof(r_payload), MSG_NOSIGNAL) < 0) { 
        perror("send"); exit(EXIT_FAILURE); 
    };

    // close active client connection, then stop listening
    close(client_fd);
    close(server_fd);

    return EXIT_SUCCESS;
}

// find member idx function
ssize_t find_member(const uint32_t *members, size_t count, uint32_t id) {
    for (size_t i = 0; i<count; i++) {
        if (members[i]==id) {
            // return idx of member id
            return (ssize_t)i;
        }
    }
    // member id not found
    return -1;
}

