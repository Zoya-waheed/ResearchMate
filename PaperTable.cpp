#include "PaperTable.h"
#include <cstddef>

PaperTable::PaperTable() {
    count = 0;
    for (int i = 0; i < TABLE_SIZE; i++) buckets[i] = NULL;
}

PaperTable::~PaperTable() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        PaperNode* cur = buckets[i];
        while (cur != NULL) {
            PaperNode* next = cur->next;
            delete cur;
            cur = next;
        }
    }
}

int PaperTable::hashFn(int id) {
    return id % TABLE_SIZE;
}

bool PaperTable::addPaper(const Paper& p) {
    if (p.id < 1 || p.id > MAX_PAPERS) return false;
    if (count >= MAX_PAPERS) return false;
    if (findById(p.id) != NULL) return false;

    PaperNode* node = new PaperNode;
    node->data = p;
    int index = hashFn(p.id);
    node->next = buckets[index];
    buckets[index] = node;
    count++;
    return true;
}

bool PaperTable::removePaper(int id) {
    int index = hashFn(id);
    PaperNode* cur = buckets[index];
    PaperNode* prev = NULL;
    while (cur != NULL) {
        if (cur->data.id == id) {
            if (prev == NULL) buckets[index] = cur->next;
            else prev->next = cur->next;
            delete cur;
            count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

Paper* PaperTable::findById(int id) {
    if (id < 1 || id > MAX_PAPERS) return NULL;
    PaperNode* cur = buckets[hashFn(id)];
    while (cur != NULL) {
        if (cur->data.id == id) return &cur->data;
        cur = cur->next;
    }
    return NULL;
}

int PaperTable::searchTitle(string word, int out[]) {
    word = toLower(word);
    int n = 0;
    for (int i = 0; i < TABLE_SIZE; i++) {
        PaperNode* cur = buckets[i];
        while (cur != NULL) {
            string title = toLower(cur->data.title);
            if (title.find(word) != string::npos) {
                out[n] = cur->data.id;
                n++;
            }
            cur = cur->next;
        }
    }
    return n;
}

int PaperTable::getAllIds(int out[]) {
    int n = 0;
    for (int i = 0; i < TABLE_SIZE; i++) {
        PaperNode* cur = buckets[i];
        while (cur != NULL) {
            out[n] = cur->data.id;
            n++;
            cur = cur->next;
        }
    }
    return n;
}

int PaperTable::getCount() {
    return count;
}

int PaperTable::bucketOf(int id) {
    return hashFn(id);
}

int PaperTable::getBucketIds(int bucket, int out[]) {
    int n = 0;
    if (bucket < 0 || bucket >= TABLE_SIZE) return 0;
    PaperNode* cur = buckets[bucket];
    while (cur != NULL) {
        out[n] = cur->data.id;
        n++;
        cur = cur->next;
    }
    return n;
}
