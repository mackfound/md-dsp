// msg.h
// header file
// contains libraries, port def, and enum/struct for quit/ack msg

#ifndef MSG_H
#define MSG_H

// lib
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

// def
#define PORT 1220 // used port
#define SERVER_ID 1
#define CLIENT_ID 2
#define IDLE_ID 3 // test non-member id
#define MAX_WENS 8

// enum for type of transmitting msg
enum { MSG_QUIT = 1, MSG_ACK = 2 };

// enum for type of quit reason (sent by transmitter)
enum { REASON_UNSET = 0, DECOM = 1 };

// enum for type of quit status code (sent by receiver)
enum { STATUS_UNSET = 0, STATUS_OK = 1, STATUS_NOT_MEMBER = 2, STATUS_BAD_LEN = 3, STATUS_BAD_TYPE = 4};

// should the pool refuse a quit that would leave it empty, or with no WEN able to lead a CVM?

// header struct
struct msg_header {
    uint32_t msg_type; // enum
    uint32_t sender; // stand-in for pk (quitter identifier)
    uint32_t len; // bytes of payload 
};

// quitter payload struct
struct quit_payload {
    uint32_t reason; // quit reason code
};

// receiver payload struct
struct ack_payload {
    uint32_t status; // server ack status code
};

#endif

// split header and payload struct to differentiate reason for quitting (given by quitter) from status of quitting (given by server)

// quitter isn't sending any state
    // followers don't write
    // what's actually the follower's can't leave
    // write-in-progress flag belongs to leader WEN

// want to transmit reason code
// risk: compromised WEN can report falsified quit (e.g., decomissioning)


// modular manifest creation syntax & example
// gramine-manifest -D[name]=value INFILE OUTFILE

// gramine-manifest -Dentry=server wen.manifest.template server.manifest
// gramine-manifest -Dentry=client wen.manifest.template client.manifest
