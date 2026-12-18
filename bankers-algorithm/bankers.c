/* Experiment 3.5 - Implementation of the Banker's Algorithm
 * ANSI C (C89). Deadlock avoidance simulation: 5 processes, 3 resource types.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define N 5               /* number of processes */
#define M 3               /* number of resource types (A, B, C) */
#define INPUT_SIZE 128

static int total[M];            /* total instances of each resource type */
static int available[M];        /* Available vector */
static int max_[N][M];          /* Max matrix */
static int alloc[N][M];         /* Allocation matrix */
static int need[N][M];          /* Need matrix: Max - Allocation */

static void init_state(void)
{
    static const int tot[M] = {10, 5, 7};
    static const int mx[N][M] = {
        {7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}
    };
    static const int al[N][M] = {
        {0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}
    };
    int i, j;
    for (j = 0; j < M; ++j) {
        total[j] = tot[j];
        available[j] = tot[j];
    }
    for (i = 0; i < N; ++i) {
        for (j = 0; j < M; ++j) {
            max_[i][j] = mx[i][j];
            alloc[i][j] = al[i][j];
            need[i][j] = max_[i][j] - alloc[i][j];
            available[j] -= alloc[i][j];
        }
    }
}

static void show_state(void)
{
    int i, j;
    puts("\n        Max      Allocation    Need");
    puts("      A  B  C     A  B  C    A  B  C");
    for (i = 0; i < N; ++i) {
        printf("P%d   ", i);
        for (j = 0; j < M; ++j) printf("%3d", max_[i][j]);
        printf("   ");
        for (j = 0; j < M; ++j) printf("%3d", alloc[i][j]);
        printf("   ");
        for (j = 0; j < M; ++j) printf("%3d", need[i][j]);
        putchar('\n');
    }
    printf("Available:  A=%d B=%d C=%d   (total A=%d B=%d C=%d)\n\n",
           available[0], available[1], available[2],
           total[0], total[1], total[2]);
}

/* Safety algorithm. Returns 1 if the current state is safe and stores the
 * safe sequence in seq[]; returns 0 otherwise. If verbose, prints each step. */
static int is_safe(int seq[N], int verbose)
{
    int work[M];
    int finish[N];
    int i, j, count = 0, found, fits;

    for (j = 0; j < M; ++j) work[j] = available[j];
    for (i = 0; i < N; ++i) finish[i] = 0;
    if (verbose) printf("  Work = (%d,%d,%d)\n", work[0], work[1], work[2]);
    for (;;) {
        found = 0;
        for (i = 0; i < N; ++i) {
            if (finish[i]) continue;
            fits = 1;
            for (j = 0; j < M; ++j) {
                if (need[i][j] > work[j]) { fits = 0; break; }
            }
            if (fits) {                      /* P(i) can finish */
                for (j = 0; j < M; ++j) work[j] += alloc[i][j];
                finish[i] = 1;
                seq[count++] = i;
                found = 1;
                if (verbose) {
                    printf("  P%d can finish -> Work = (%d,%d,%d)\n",
                           i, work[0], work[1], work[2]);
                }
                break;
            }
        }
        if (!found) break;
    }
    if (verbose && count < N) {
        puts("  No remaining process has Need <= Work.");
    }
    return count == N;
}

static void print_sequence(const int seq[N])
{
    int i;
    printf("<");
    for (i = 0; i < N; ++i) printf("%sP%d", i ? ", " : "", seq[i]);
    printf(">");
}

/* Banker's algorithm: evaluate Request(pid)[] and grant it only if it
 * leaves the system in a safe state. Returns 1 if granted, 0 otherwise. */
static int request_resources(int pid, const int req[M])
{
    int j, seq[N];

    if (pid < 0 || pid >= N) {
        puts("Error: process ID must be between 0 and 4.");
        return 0;
    }
    for (j = 0; j < M; ++j) {
        if (req[j] < 0) {
            puts("Error: request amounts must not be negative.");
            return 0;
        }
    }
    for (j = 0; j < M; ++j) {                      /* step 1 */
        if (req[j] > need[pid][j]) {
            printf("INVALID: P%d requests %d of %c but its remaining need is %d.\n",
                   pid, req[j], 'A' + j, need[pid][j]);
            return 0;
        }
    }
    for (j = 0; j < M; ++j) {                      /* step 2 */
        if (req[j] > available[j]) {
            printf("WAIT: only %d of %c available but P%d requests %d; P%d must wait.\n",
                   available[j], 'A' + j, pid, req[j], pid);
            return 0;
        }
    }
    for (j = 0; j < M; ++j) {                      /* step 3: try it */
        available[j] -= req[j];
        alloc[pid][j] += req[j];
        need[pid][j] -= req[j];
    }
    printf("Tentative allocation to P%d made; safety check:\n", pid);
    if (is_safe(seq, 1)) {                         /* step 4 */
        printf("GRANTED: state is safe, safe sequence ");
        print_sequence(seq);
        puts(".");
        return 1;
    }
    for (j = 0; j < M; ++j) {                      /* roll back */
        available[j] += req[j];
        alloc[pid][j] -= req[j];
        need[pid][j] += req[j];
    }
    printf("DENIED: the state would be unsafe; allocation to P%d rolled back.\n", pid);
    return 0;
}

/* A process returns units of one resource type. */
static int release_resources(int pid, int type, int n)
{
    if (pid < 0 || pid >= N || type < 0 || type >= M) {
        puts("Error: invalid process ID or resource type.");
        return 0;
    }
    if (n <= 0 || n > alloc[pid][type]) {
        printf("Error: P%d holds only %d of %c.\n", pid, alloc[pid][type], 'A' + type);
        return 0;
    }
    alloc[pid][type] -= n;
    need[pid][type] += n;
    available[type] += n;
    printf("RELEASED: P%d returned %d of %c.\n", pid, n, 'A' + type);
    return 1;
}

static void showhelp(void)
{
    puts("Commands:");
    puts("  request(pid,type,n)    P(pid) requests n units of resource type (0=A,1=B,2=C)");
    puts("  requestv(pid,a,b,c)    P(pid) requests a, b, c units of A, B, C at once");
    puts("  release(pid,type,n)    P(pid) returns n units of a resource type");
    puts("  show                   display Available, Max, Allocation and Need");
    puts("  safe                   run the safety check on the current state");
    puts("  reset                  restore the initial state");
    puts("  help, exit");
}

int main(void)
{
    char line[INPUT_SIZE];
    int a, b, c, d, scanned, used, seq[N], req[M];

    init_state();
    puts("Experiment 3.5 - Banker's Algorithm");
    puts("5 processes (P0-P4), 3 resource types (A, B, C)");
    showhelp();
    for (;;) {
        printf("cmd> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;
        line[strcspn(line, "\r\n")] = '\0';
        if (strcmp(line, "exit") == 0) {
            break;
        } else if (strcmp(line, "show") == 0) {
            show_state();
        } else if (strcmp(line, "safe") == 0) {
            if (is_safe(seq, 1)) {
                printf("The state is SAFE, safe sequence ");
                print_sequence(seq);
                puts(".");
            } else {
                puts("The state is UNSAFE.");
            }
        } else if (strcmp(line, "reset") == 0) {
            init_state();
            puts("Initial state restored.");
        } else if (strcmp(line, "help") == 0) {
            showhelp();
        } else if (strncmp(line, "requestv", 8) == 0) {
            used = 0;
            scanned = sscanf(line, "requestv(%d,%d,%d,%d) %n", &a, &b, &c, &d, &used);
            if (scanned == 4 && used > 0 && line[used] == '\0') {
                req[0] = b; req[1] = c; req[2] = d;
                request_resources(a, req);
            } else {
                puts("Usage: requestv(pid,a,b,c)");
                puts("Example: requestv(1,1,0,2)");
            }
        } else if (strncmp(line, "request", 7) == 0) {
            used = 0;
            scanned = sscanf(line, "request(%d,%d,%d) %n", &a, &b, &c, &used);
            if (scanned == 3 && used > 0 && line[used] == '\0') {
                if (b < 0 || b >= M) {
                    puts("Error: resource type must be 0, 1 or 2.");
                } else {
                    req[0] = req[1] = req[2] = 0;
                    req[b] = c;
                    if (c <= 0) puts("Error: the number requested must be positive.");
                    else request_resources(a, req);
                }
            } else {
                puts("Usage: request(pid,type,n)");
                puts("Example: request(1,0,2)");
            }
        } else if (strncmp(line, "release", 7) == 0) {
            used = 0;
            scanned = sscanf(line, "release(%d,%d,%d) %n", &a, &b, &c, &used);
            if (scanned == 3 && used > 0 && line[used] == '\0') {
                release_resources(a, b, c);
            } else {
                puts("Usage: release(pid,type,n)");
                puts("Example: release(1,0,1)");
            }
        } else if (line[0] != '\0') {
            puts("Unknown command. Type help.");
        }
    }
    puts("Simulation finished.");
    return 0;
}
