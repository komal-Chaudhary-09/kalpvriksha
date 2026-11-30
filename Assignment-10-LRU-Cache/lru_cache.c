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
    Node* n = (Node*)malloc(sizeof(Node));
    n->key = key;
    strcpy(n->data, data);
    n->prev = n->next = n->hnext = NULL;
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

void createCache(int capacity) {
    if (front != NULL)
        clearCache();
    cap = capacity;
    front = newNode(-1, "");
    rear = newNode(-1, "");
    front->next = rear;
    rear->prev = front;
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
    Node* n = findNode(key);
    if (n != NULL) {
        strcpy(n->data, value);
        detach(n);
        attachFront(n);
        return;
    }

    if (count == cap) {
        Node* last = rear->prev;
        detach(last);
        removeFromMap(last->key);
        free(last);
        count--;
    }

    n = newNode(key, value);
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
            scanf("%d", &size);
            createCache(size);
        }
        else if (strcmp(cmd, "put") == 0) {
            int key;
            char data[256];
            scanf("%d %255s", &key, data);
            if (front != NULL)
                put(key, data);
        }
        else if (strcmp(cmd, "get") == 0) {
            int key;
            scanf("%d", &key);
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