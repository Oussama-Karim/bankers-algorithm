# Experiment 3.5 - Implementation of the Banker's Algorithm

Computer Operating Systems laboratory, School of Computer Science and Technology,
Southwest University of Science and Technology.

Author: Oussama Karim

A simulation of deadlock avoidance in ANSI C (C89): 5 processes (P0-P4) and 3 resource
types (A, B, C with 10, 5 and 7 units). It keeps the Available vector and the Max,
Allocation and Need matrices, and grants a request only if the safety algorithm finds
a safe sequence.

## Build and run

```
gcc -std=c89 -Wall -Wextra -pedantic -o bankers bankers.c
./bankers
```

Run the test script used in the report:

```
./bankers < tests/requests.txt
```

## Commands

| Command | Meaning |
|---|---|
| `request(pid,type,n)` | process `pid` requests `n` units of resource type `type` (0=A, 1=B, 2=C) |
| `requestv(pid,a,b,c)` | request several resource types at once |
| `release(pid,type,n)` | process returns `n` units of a resource type |
| `show` | display Available, Max, Allocation and Need |
| `safe` | run the safety check on the current state |
| `reset` | restore the initial state |
| `help`, `exit` | list commands, quit |

A request is reported as `INVALID` (exceeds the remaining need), `WAIT` (not enough free
resources), `DENIED` (the resulting state would be unsafe, allocation rolled back) or
`GRANTED` (safe, with the safe sequence).
