
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 2003

typedef struct Node {
    int key;
    char data[256];
    struct Node *prev, *next, *hnext;
} Node;

Node *table[TABLE_SIZE];
Node *front = NULL, *rear = NULL;
int cap = 0, count = 0;

int hashKey(int key) {
    int h = key % TABLE_SIZE;
    if (h < 0)
        h += TABLE_SIZE;
    return h;
}

Node* findNode(int key) {
    Node* p = table[hashKey(key)];
    while (p != NULL && p->key != key)
        p = p->hnext;
    return p;
}

void addToMap(Node* n) {
    int h = hashKey(n->key);
    n->hnext = table[h];
    table[h] = n;
}

void removeFromMap(int key) {
    Node** pp = &table[hashKey(key)];

    while (*pp != NULL) {
        if ((*pp)->key == key) {
            *pp = (*pp)->hnext;
            return;
        }
        pp = &(*pp)->hnext;
    }
}

Node* newNode(int key, const char* data) {
    Node* n = malloc(sizeof(Node));

    if (n == NULL)
        return NULL;

    n->key = key;
    strcpy(n->data, data);
    n->prev = NULL;
    n->next = NULL;
    n->hnext = NULL;

    return n;
}

void detach(Node* n) {
    n->prev->next = n->next;
    n->next->prev = n->prev;
}

void attachFront(Node* n) {
    n->next = front->next;
    n->prev = front;
    front->next->prev = n;
    front->next = n;
}

void clearCache() {
    Node* cur = front;

    while (cur != NULL) {
        Node* temp = cur->next;
        free(cur);
        cur = temp;
    }

    front = rear = NULL;
    memset(table, 0, sizeof(table));
    count = 0;
}

int createCache(int capacity) {
    if (capacity < 0)
        return 0;

    Node* newFront = newNode(-1, "");
    if (newFront == NULL)
        return 0;

    Node* newRear = newNode(-1, "");
    if (newRear == NULL) {
        free(newFront);
        return 0;
    }

    newFront->next = newRear;
    newRear->prev = newFront;

    if (front != NULL)
        clearCache();

    front = newFront;
    rear = newRear;
    cap = capacity;

    return 1;
}

char* get(int key) {
    Node* n = findNode(key);

    if (n == NULL)
        return NULL;

    detach(n);
    attachFront(n);

    return n->data;
}

void put(int key, const char* value) {
    if (cap <= 0)
        return;

    Node* n = findNode(key);

    if (n != NULL) {
        strcpy(n->data, value);
        detach(n);
        attachFront(n);
        return;
    }

    n = newNode(key, value);

    if (n == NULL)
        return;

    if (count == cap) {
        Node* last = rear->prev;

        detach(last);
        removeFromMap(last->key);
        free(last);
        count--;
    }

    attachFront(n);
    addToMap(n);
    count++;
}

int main() {
    char cmd[50];

    while (scanf("%49s", cmd) == 1) {
        if (strcmp(cmd, "exit") == 0)
            break;

        if (strcmp(cmd, "createCache") == 0) {
            int size;

            if (scanf("%d", &size) != 1)
                break;

            if (!createCache(size))
                printf("Cache creation failed\n");
        }
        else if (strcmp(cmd, "put") == 0) {
            int key;
            char data[256];

            if (scanf("%d %255s", &key, data) != 2)
                break;

            if (front != NULL)
                put(key, data);
        }
        else if (strcmp(cmd, "get") == 0) {
            int key;

            if (scanf("%d", &key) != 1)
                break;

            char* res = (front != NULL) ? get(key) : NULL;

            if (res != NULL)
                printf("%s\n", res);
            else
                printf("NULL\n");
        }
    }

    if (front != NULL)
        clearCache();

    return 0;
}
