// client.c
// standard socket client
// acts as 1 of 2 WENs; communicates and transmits quit, status, metadata

// header file
#include "msg.h"

int main(int argc, char *argv[]) {

    // IPv4 address structure
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = htonl(INADDR_LOOPBACK),
        .sin_port = htons(PORT)
    };

    // create TCP socket stream
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { 
        perror("socket"); exit(EXIT_FAILURE); 
    }

    // TCP handshake
    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) { 
        perror("connect"); exit(EXIT_FAILURE); 
    };

    // msg header format to send
    struct msg_header q_header = { 0 };
    // msg payload format to send
    struct quit_payload q_payload = { 0 };

    // fill default values of quitter header and payload
    q_header.msg_type = MSG_QUIT;
    q_header.sender = CLIENT_ID;
    q_header.len = sizeof(q_payload);
    q_payload.reason = DECOM; // default is decommissioning


    // TESTING: WANT TO PASS VALID/INVALID VALUES WITHOUT CODE MODIFICATION
    if (argc > 1) {
        q_header.msg_type = strtoul(argv[1], NULL, 10);
    } 
    if (argc > 2) {
        q_header.sender = strtoul(argv[2], NULL, 10);
    } 
    if (argc > 3) {
        q_header.len = strtoul(argv[3], NULL, 10);
    }
    if (argc > 4) {
        q_payload.reason = strtoul(argv[4], NULL, 10);
    }
    

    // transmit header
    if (send(sock, &q_header, sizeof(q_header), MSG_NOSIGNAL) < 0) { 
        perror("send"); exit(EXIT_FAILURE); 
    };

    // transmit payload
    if (send(sock, &q_payload, sizeof(q_payload), MSG_NOSIGNAL) < 0) { 
        perror("send"); exit(EXIT_FAILURE); 
    };
   

    // init msg header for receiver
    struct msg_header r_header = { 0 };
    // init msg payload for receiver
    struct ack_payload r_payload = { 0 };

    // read incoming bytes from server ack into buffer 
    // long types that avoid int type comparison warnings
    size_t readbytes = 0;
    ssize_t n;

    // read server ack header
    // while number of readbytes is less than the size of msg
    while (readbytes < sizeof(r_header)) {
        
        // read in additional bytes leftover (using char pointer to start of msg struct offset with total number of bytes read) from last read and add to total count
        n = read(sock, (char*)&r_header+readbytes, sizeof(r_header)-readbytes);

        // check for byte read error or eof    
        if (n < 0) {
            perror("read"); exit(EXIT_FAILURE); 
        } else if (n==0) {
            fprintf(stderr, "peer [enclave] closed early\n"); exit(EXIT_FAILURE);
        }

        // increment total number of bytes read by amount read in this iteration
        readbytes += n;
    }

    // check if receiver (return) msg type is ACK
    if (r_header.msg_type == MSG_ACK) {
        // check if stated len = intended len
        if (r_header.len == sizeof(r_payload)) {
            // read in ack payload
            readbytes = 0;
            while (readbytes < sizeof(r_payload)) {
                
                // read in additional bytes leftover (using char pointer to start of msg struct offset with total number of bytes read) from last read and add to total count
                n = read(sock, (char*)&r_payload+readbytes, sizeof(r_payload)-readbytes);

                // check for byte read error or eof    
                if (n < 0) {
                    perror("read"); exit(EXIT_FAILURE); 
                } else if (n==0) {
                    fprintf(stderr, "peer [enclave] closed early\n"); exit(EXIT_FAILURE);
 
                }
                // increment total number of bytes read by amount read in this iteration
                readbytes += n;
            }
        } else {    
            fprintf(stderr, "len\n");
            return EXIT_FAILURE;
        }
    } else {
        // no ack sent and/or msg type unrecognized
        fprintf(stderr, "no ack\n");
        return EXIT_FAILURE;
    }

    // print status of quit request
    printf("quit status from server:%u\n", r_payload.status);

    // close connection
    close(sock);

    // only exit success if received status_ok
    if (r_payload.status==STATUS_OK) {
        return EXIT_SUCCESS;
    } else {
        return EXIT_FAILURE;
    }
}
