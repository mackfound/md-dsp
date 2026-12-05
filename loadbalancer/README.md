# loadbalancer

a proof of concept for a Warden Enclave (WEN) quitting a multi-WEN pool, following the multi-WEN extension in Vordr's Appendix F (Koirala et al., ePrint 2026/1472). Written in C and run under Gramine.

* **scope:** one follower WEN quits voluntarily. It sends a quit message to a peer, the peer validates it and removes the quitter from its membership list, and the peer replies with an ack. Leader quit, forced quit, and acks from more than one peer are not implemented.
* **protocol only.** Everything runs under `gramine-direct`, which starts no enclave: no MrEnclave, no sealing, and no attestation. Nothing here demonstrates a security property. Under `gramine-sgx`, peers would authenticate through an RA-TLS connection set up at join; here that is a stub.
* the two processes talk over one-shot TCP on localhost (port 1220). Both have to run on the same host: the wire structs are sent raw, so padding and byte order aren't handled.

## files

* `msg.h`: wire structs, message, reason and status enums, and member IDs.
* `server.c`: the receiving WEN. It holds the membership list (`1 2 3`) and validates and applies a quit.
* `client.c`: the quitting WEN. Its exit code is 0 only if the ack carries `STATUS_OK`.
* `wen.manifest.template`: one Gramine template for both binaries, chosen with `-Dentry=`.
* `run_tests.py`: test harness. Each run starts a fresh server, runs one client, and checks the ack status, the server's final membership list, and the client's exit code.

## wire format

* header: `msg_type`, `sender`, `len`, all `uint32_t`. `len` is the size of the payload that follows.
* payloads: `quit_payload { reason }` and `ack_payload { status }`.
* each message is sent as two writes, the header then the payload, and read back with two exact-length reads.
* where an enum has an unset value, it is 0, so a zeroed field is never read as valid (the message types start at 1).

the server checks in this order: type, then `len`, then membership, then it reads the payload. The membership list is changed only after every check passes.

## build and run

```
gcc -Wall -o server server.c
gcc -Wall -o client client.c
gramine-manifest -Dentry=server wen.manifest.template server.manifest
gramine-manifest -Dentry=client wen.manifest.template client.manifest
```

regenerate the manifests after every rebuild; they record a hash of each binary.

```
./server &              # or: gramine-direct server &
./client [type] [sender] [len] [reason]   # defaults: 1 2 4 1
python3 run_tests.py [native|gramine]     # default: both
```

the server handles a single connection and then exits, so restart it before each client.

## tests

as of 2026-12-04, 17 of 21 rows pass both natively and under `gramine-direct`. The other 4 are marked `TBD` in `run_tests.py` and are skipped: they depend on policy decisions not yet made:

* a quit sent under the receiver's own ID
* `REASON_UNSET`
* a reason value past the last one defined
* whether the reason is checked before or after membership

## development-only settings

* `loader.insecure__use_cmdline_argv = true` lets the client take its test arguments from the command line. Under SGX this would let the untrusted host choose the enclave's arguments.
* `sgx.debug = true` in the template is ignored by `gramine-direct`.

## notes

* under `gramine-direct`, the program's stderr appears to come out on the host's stdout, so `run_tests.py` searches both streams.
* not handled yet: the payload of a rejected quit is left unread. That's harmless with one-shot connections, but it has to change before connections become persistent.
