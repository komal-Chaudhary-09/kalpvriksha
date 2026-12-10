
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#else

#endif

#define HASH_SIZE 1009
#define NAME_SIZE 64

typedef enum {
    READY,
    WAITING,
    TERMINATED
} ProcessState;

typedef struct Process {
    char name[NAME_SIZE];
    int pid;
    int cpu_burst;
    int cpu_remaining;
    int cpu_executed;
    int io_start;
    int io_duration;
    int io_remaining;
    int io_elapsed;
    int io_started;
    int waiting_time;
    int completion_time;
    ProcessState state;
} Process;

typedef struct HashNode {
    Process *process;
    struct HashNode *next;
} HashNode;

typedef struct {
    HashNode *table[HASH_SIZE];
} HashMap;

typedef struct QueueNode {
    Process *process;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
} Queue;

typedef struct {
    int pid;
    int kill_time;
} KillEvent;

void wait_one_second() {
#ifdef _WIN32
    Sleep(1000);
#else
    sleep(1);
#endif
}

int hashFunction(int pid) {
    return abs(pid) % HASH_SIZE;
}

void initializeHashMap(HashMap *map) {
    for (int i = 0; i < HASH_SIZE; i++) {
        map->table[i] = NULL;
    }
}

void insertProcess(HashMap *map, Process *process) {
    int index = hashFunction(process->pid);

    HashNode *newNode = malloc(sizeof(HashNode));

    if (newNode == NULL) {
        exit(1);
    }

    newNode->process = process;
    newNode->next = map->table[index];

    map->table[index] = newNode;
}

Process *searchProcess(HashMap *map, int pid) {
    int index = hashFunction(pid);

    HashNode *temp = map->table[index];

    while (temp != NULL) {
        if (temp->process->pid == pid) {
            return temp->process;
        }

        temp = temp->next;
    }

    return NULL;
}

void freeHashMap(HashMap *map) {
    for (int i = 0; i < HASH_SIZE; i++) {
        HashNode *temp = map->table[i];

        while (temp != NULL) {
            HashNode *next = temp->next;

            free(temp->process);
            free(temp);

            temp = next;
        }
    }
}

void initializeQueue(Queue *q) {
    q->front = NULL;
    q->rear = NULL;
}

int isEmpty(Queue *q) {
    return q->front == NULL;
}

void enqueue(Queue *q, Process *process) {
    QueueNode *newNode = malloc(sizeof(QueueNode));

    if (newNode == NULL) {
        exit(1);
    }

    newNode->process = process;
    newNode->next = NULL;

    if (q->rear == NULL) {
        q->front = newNode;
        q->rear = newNode;
    } else {
        q->rear->next = newNode;
        q->rear = newNode;
    }
}

Process *dequeue(Queue *q) {
    if (isEmpty(q)) {
        return NULL;
    }

    QueueNode *temp = q->front;

    Process *process = temp->process;

    q->front = q->front->next;

    if (q->front == NULL) {
        q->rear = NULL;
    }

    free(temp);

    return process;
}

void removeFromQueue(Queue *q, int pid) {
    QueueNode *temp = q->front;
    QueueNode *prev = NULL;

    while (temp != NULL) {
        if (temp->process->pid == pid) {

            if (prev == NULL) {
                q->front = temp->next;
            } else {
                prev->next = temp->next;
            }

            if (q->rear == temp) {
                q->rear = prev;
            }

            free(temp);
            return;
        }

        prev = temp;
        temp = temp->next;
    }
}

void updateWaitingQueue(Queue *waiting, Queue *ready) {
    QueueNode *temp = waiting->front;
    QueueNode *prev = NULL;

    while (temp != NULL) {
        QueueNode *next = temp->next;

        temp->process->io_remaining--;
        temp->process->io_elapsed++;

        if (temp->process->io_remaining <= 0) {

            if (prev == NULL) {
                waiting->front = next;
            } else {
                prev->next = next;
            }

            if (waiting->rear == temp) {
                waiting->rear = prev;
            }

            Process *process = temp->process;

            process->state = READY;

            free(temp);

            enqueue(ready, process);

        } else {
            prev = temp;
        }

        temp = next;
    }
}

void updateReadyWaitingTime(Queue *ready) {
    QueueNode *temp = ready->front;

    while (temp != NULL) {
        temp->process->waiting_time++;
        temp = temp->next;
    }
}

void terminateProcess(
    Process *process,
    Queue *ready,
    Queue *waiting,
    Queue *terminated,
    Process **running,
    int currentTime
) {
    if (process == NULL || process->state == TERMINATED) {
        return;
    }

    removeFromQueue(ready, process->pid);
    removeFromQueue(waiting, process->pid);

    if (*running == process) {
        *running = NULL;
    }

    process->state = TERMINATED;
    process->completion_time = currentTime;

    enqueue(terminated, process);
}

int compareKillEvents(const void *a, const void *b) {
    const KillEvent *x = a;
    const KillEvent *y = b;

    if (x->kill_time < y->kill_time) return -1;
    if (x->kill_time > y->kill_time) return 1;

    return 0;
}

void displayResults(Queue *terminated) {
    printf("\n");
    printf("=============== PROCESS RESULTS ===============\n");

    printf("%-10s %-15s %-12s %-10s %-15s %-12s\n",
           "PID",
           "NAME",
           "CPU_BURST",
           "IO_TIME",
           "TURNAROUND",
           "WAITING");

    QueueNode *temp = terminated->front;

    while (temp != NULL) {
        Process *p = temp->process;

        printf("%-10d %-15s %-12d %-10d %-15d %-12d\n",
               p->pid,
               p->name,
               p->cpu_burst,
               p->io_elapsed,
               p->completion_time,
               p->waiting_time);

        temp = temp->next;
    }
}

void freeQueue(Queue *q) {
    while (!isEmpty(q)) {
        dequeue(q);
    }
}

int main() {

    HashMap map;

    Queue ready;
    Queue waiting;
    Queue terminated;

    initializeHashMap(&map);

    initializeQueue(&ready);
    initializeQueue(&waiting);
    initializeQueue(&terminated);

    Process **processList = NULL;
    KillEvent *killEvents = NULL;

    int processCount = 0;
    int killCount = 0;

    char line[256];

    printf("Enter process details and KILL events:\n");

    while (fgets(line, sizeof(line), stdin) != NULL) {

        char first[NAME_SIZE];

        if (sscanf(line, "%63s", first) != 1) {
            continue;
        }

        if (strcmp(first, "KILL") == 0) {

            KillEvent event;

            if (sscanf(line, "%*s %d %d",
                       &event.pid,
                       &event.kill_time) != 2) {
                printf("Invalid KILL event.\n");
                return 1;
            }

            if (event.kill_time < 0) {
                printf("Invalid kill time.\n");
                return 1;
            }

            killEvents = realloc(
                killEvents,
                (killCount + 1) * sizeof(KillEvent)
            );

            if (killEvents == NULL) {
                exit(1);
            }

            killEvents[killCount++] = event;

        } else {

            Process *process = calloc(1, sizeof(Process));

            if (process == NULL) {
                exit(1);
            }

            if (sscanf(line, "%63s %d %d %d %d",
                       process->name,
                       &process->pid,
                       &process->cpu_burst,
                       &process->io_start,
                       &process->io_duration) != 5) {

                free(process);
                printf("Invalid process details.\n");
                return 1;
            }

            if (process->cpu_burst <= 0 ||
                process->io_start < 0 ||
                process->io_start > process->cpu_burst ||
                process->io_duration < 0) {

                free(process);
                printf("Invalid process values.\n");
                return 1;
            }

            if (searchProcess(&map, process->pid) != NULL) {
                free(process);
                printf("Duplicate PID found.\n");
                return 1;
            }

            process->cpu_remaining = process->cpu_burst;
            process->state = READY;

            insertProcess(&map, process);

            processList = realloc(
                processList,
                (processCount + 1) * sizeof(Process *)
            );

            if (processList == NULL) {
                exit(1);
            }

            processList[processCount++] = process;

            enqueue(&ready, process);
        }
    }

    qsort(
        killEvents,
        killCount,
        sizeof(KillEvent),
        compareKillEvents
    );

    for (int i = 0; i < processCount; i++) {

        Process *p = processList[i];

        if (p->io_start == 0 && p->io_duration > 0) {

            removeFromQueue(&ready, p->pid);

            p->io_started = 1;
            p->io_remaining = p->io_duration;
            p->state = WAITING;

            enqueue(&waiting, p);
        }
    }

    Process *running = NULL;

    int currentTime = 0;
    int terminatedCount = 0;
    int killIndex = 0;

    while (terminatedCount < processCount) {

        while (killIndex < killCount &&
               killEvents[killIndex].kill_time == currentTime) {

            Process *p = searchProcess(
                &map,
                killEvents[killIndex].pid
            );

            if (p != NULL && p->state != TERMINATED) {

                terminateProcess(
                    p,
                    &ready,
                    &waiting,
                    &terminated,
                    &running,
                    currentTime
                );

                terminatedCount++;
            }

            killIndex++;
        }

        if (running == NULL && !isEmpty(&ready)) {

            running = dequeue(&ready);
        }

        updateReadyWaitingTime(&ready);

        if (running != NULL) {

            running->cpu_remaining--;
            running->cpu_executed++;
        }

        updateWaitingQueue(&waiting, &ready);

        if (running != NULL) {

            if (running->cpu_remaining == 0) {

                Process *finished = running;

                running = NULL;

                terminateProcess(
                    finished,
                    &ready,
                    &waiting,
                    &terminated,
                    &running,
                    currentTime + 1
                );

                terminatedCount++;

            } else if (
                running->cpu_executed == running->io_start &&
                running->io_duration > 0 &&
                !running->io_started
            ) {

                running->io_started = 1;
                running->io_remaining = running->io_duration;
                running->state = WAITING;

                enqueue(&waiting, running);

                running = NULL;
            }
        }

        wait_one_second();

        currentTime++;
    }

    displayResults(&terminated);

    freeQueue(&terminated);

    freeHashMap(&map);

    free(processList);
    free(killEvents);

    return 0;
}
