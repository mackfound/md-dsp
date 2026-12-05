# loadbalancer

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

## build and run

```
gcc -o server server.c
gcc -o client client.c
gramine-manifest -Dentry=server wen.manifest.template server.manifest
gramine-manifest -Dentry=client wen.manifest.template client.manifest
```

regenerate the manifests after every rebuild; they record a hash of each binary.

```
./server &              # or: gramine-direct server &
./client [type] [sender] [len] [reason]   # defaults: 1 2 4 1
python3 run_tests.py [native|gramine]     # default: both
```

## development-only settings

* `loader.insecure__use_cmdline_argv = true` lets the client take its test arguments from the command line. Under SGX this would let the untrusted host choose the enclave's arguments.
* `sgx.debug = true` in the template is ignored by `gramine-direct`.
