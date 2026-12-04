#include "IdList.h"

bool hasId(IdNode* head, int id) {
    IdNode* cur = head;
    while (cur != NULL) {
        if (cur->id == id) return true;
        cur = cur->next;
    }
    return false;
}

void addId(IdNode*& head, int id) {
    if (hasId(head, id)) return;
    IdNode* node = new IdNode;
    node->id = id;
    node->next = NULL;
    if (head == NULL) {
        head = node;
        return;
    }
    IdNode* cur = head;
    while (cur->next != NULL) cur = cur->next;
    cur->next = node;
}

void removeId(IdNode*& head, int id) {
    IdNode* cur = head;
    IdNode* prev = NULL;
    while (cur != NULL) {
        if (cur->id == id) {
            if (prev == NULL) head = cur->next;
            else prev->next = cur->next;
            delete cur;
            return;
        }
        prev = cur;
        cur = cur->next;
    }
}

void clearIds(IdNode*& head) {
    while (head != NULL) {
        IdNode* next = head->next;
        delete head;
        head = next;
    }
}

int countIds(IdNode* head) {
    int count = 0;
    while (head != NULL) {
        count++;
        head = head->next;
    }
    return count;
}
