#include "MaxHeap.h"

MaxHeap::MaxHeap() {
    count = 0;
}

void MaxHeap::moveUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (items[i].score > items[parent].score) {
            HeapItem temp = items[i];
            items[i] = items[parent];
            items[parent] = temp;
            i = parent;
        } else {
            break;
        }
    }
}

void MaxHeap::moveDown(int i) {
    while (true) {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int biggest = i;
        if (left < count && items[left].score > items[biggest].score) biggest = left;
        if (right < count && items[right].score > items[biggest].score) biggest = right;
        if (biggest == i) break;
        HeapItem temp = items[i];
        items[i] = items[biggest];
        items[biggest] = temp;
        i = biggest;
    }
}

bool MaxHeap::push(int id, int score) {
    if (count >= MAX_PAPERS) return false;
    items[count].id = id;
    items[count].score = score;
    moveUp(count);
    count++;
    return true;
}

bool MaxHeap::pop(HeapItem& result) {
    if (count == 0) return false;
    result = items[0];
    count--;
    items[0] = items[count];
    moveDown(0);
    return true;
}

bool MaxHeap::isEmpty() {
    return count == 0;
}

int MaxHeap::getCount() {
    return count;
}

int MaxHeap::getItems(HeapItem out[]) {
    for (int i = 0; i < count; i++) out[i] = items[i];
    return count;
}
