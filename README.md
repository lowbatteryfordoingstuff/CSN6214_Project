# CSN6214 – Operating Systems Group Project

**Group Members:**
- Member A: SIM HEYUE (Server Child Logic, Client Setup, Reassembly, Min/Max, Makefile)
- Member B: ANGELITA A/P MOGAN (Server Main Accept Loop, Client Children Receive, Parallel Sort, run_test.sh, Part 2 Logging)

---

## Project Overview
This project implements a two-machine client-server system that:
1. Transfers a file >1GB of integer values using a Producer-Consumer pattern across multiple child processes and network sockets.
2. Automatically triggers a multi-threaded analytics process that computes minimum, maximum, and sorted output using both data and task parallelism.

---

## How to Build
Simply run:
```bash
make
