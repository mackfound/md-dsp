#!/usr/bin/env python3
"""Quit PoC tests. Run from the folder with server, client and manifests:
    python3 run_tests.py [native|gramine]    (default: both)
Readiness is checked via /proc/net/tcp, not by connecting: the server accepts
only one connection, so a probe would be taken as the client.
Error text is searched in stdout+stderr: under gramine-direct the app's stderr
appears to arrive on the host's stdout."""
import socket, subprocess as sp, sys, time

PORT, OK, NOT_MEMBER, BAD_LEN, BAD_TYPE, FULL, TBD = 1220, 1, 2, 3, 4, "1 2 3", None

ROWS = [  # id, client args, status, last member list, client exit
    ("1 default",              [],               OK,         "1 3", 0),
    ("2 explicit defaults",    "1 2 4 1",        OK,         "1 3", 0),
    ("3 remove last",          "1 3",            OK,         "1 2", 0),
    ("4 own ID quits",         "1 1",            TBD,        TBD,   TBD),
    ("5 non-member",           "1 99",           NOT_MEMBER, FULL,  1),
    ("6 unknown type",         "7",              BAD_TYPE,   FULL,  1),
    ("7 zero type",            "0",              BAD_TYPE,   FULL,  1),
    ("8 ACK as request",       "2",              BAD_TYPE,   FULL,  1),
    ("9 len short",            "1 2 3",          BAD_LEN,    FULL,  1),
    ("10 len zero",            "1 2 0",          BAD_LEN,    FULL,  1),
    ("11 len long",            "1 2 8",          BAD_LEN,    FULL,  1),
    ("12 REASON_UNSET",        "1 2 4 0",        TBD,        TBD,   TBD),
    ("13 reason out of range", "1 2 4 9",        TBD,        TBD,   TBD),
    ("14 type + non-member",   "7 99",           BAD_TYPE,   FULL,  1),
    ("15 len + non-member",    "1 99 3",         BAD_LEN,    FULL,  1),
    ("16 non-member + unset",  "1 99 4 0",       TBD,        TBD,   TBD),
    ("17 non-numeric",         "abc",            BAD_TYPE,   FULL,  1),
    ("18 negative wraps",      "1 -1",           NOT_MEMBER, FULL,  1),
]

def listening():
    with open("/proc/net/tcp") as f:
        return any(l.split()[1].endswith(f":{PORT:04X}") and l.split()[3] == "0A"
                   for l in list(f)[1:])

def cmd(pre, name, args=()):
    return pre + ([name] if pre else [f"./{name}"]) + list(args)

def with_server(pre, action):
    """Start a server, run action(), return (action result, server out, server err, hung)."""
    srv = sp.Popen(cmd(pre, "server"), stdout=sp.PIPE, stderr=sp.PIPE, text=True)
    end = time.time() + (15 if pre else 3)
    while not listening():
        if srv.poll() is not None or time.time() > end:
            srv.kill()
            return None, "", "server never listened: " + srv.communicate()[1].strip(), False
        time.sleep(0.05)
    res = action()
    try:
        return (res, *srv.communicate(timeout=5), False)
    except sp.TimeoutExpired:
        srv.kill()
        return (res, *srv.communicate(), True)

def client(pre, args):
    try:
        return sp.run(cmd(pre, "client", args), capture_output=True, text=True, timeout=5)
    except sp.TimeoutExpired:
        return None

def check_row(pre, args, status, members, code):
    args = args.split() if isinstance(args, str) else args
    c, out, err, hung = with_server(pre, lambda: client(pre, args))
    if c is None:
        return f"client/server failed: {err}"
    got = next((int(l.split(":")[1]) for l in c.stdout.splitlines() if l.startswith("quit status")), None)
    lines = out.splitlines()
    last = [lines[i + 1].strip() for i, l in enumerate(lines[:-1]) if l == "membership list:"]
    errs = [f"status {got}!={status}"] * (got != status) + \
           [f"members '{last[-1] if last else None}'!='{members}'"] * ((last[-1] if last else None) != members) + \
           [f"exit {c.returncode}!={code}"] * (c.returncode != code) + ["server hung"] * hung
    return "; ".join(errs)

def partial_header():
    with socket.create_connection(("127.0.0.1", PORT), timeout=5) as s:
        s.sendall(b"\x01\x00\x00\x00"); s.shutdown(socket.SHUT_WR)
        try: return s.recv(64)
        except OSError: return b""

def special(pre):
    while listening(): time.sleep(0.05)
    c = client(pre, [])
    yield "19 no server", "" if c and c.returncode == 1 and "refused" in c.stdout + c.stderr else "expected connection refused"
    errs = ["".join(with_server(pre, lambda: client(pre, []))[1:3]) for _ in range(2)]
    yield "20 immediate rebind", "; ".join(e for e in errs if "in use" in e or "never" in e)
    got, out, err, hung = with_server(pre, partial_header); err = out + err
    yield "21 partial header", "" if got == b"" and "closed early" in err and not hung else f"ack={got!r} err={err.strip()!r}"

def run(name, pre):
    print(f"\n=== {name} ===")
    results = [(r[0], "SKIP" if r[2] is TBD else check_row(pre, *r[1:])) for r in ROWS] + list(special(pre))
    for rid, e in results:
        print(f"{'SKIP' if e == 'SKIP' else 'FAIL' if e else 'PASS'}  {rid}" + (f"  -- {e}" if e and e != "SKIP" else ""))
    return sum(1 for _, e in results if e and e != "SKIP")

modes = {"native": [], "gramine": ["gramine-direct"]}
picked = sys.argv[1:] or list(modes)
sys.exit(1 if sum(run(m, modes[m]) for m in picked) else 0)
