#pragma once
#include <cstddef>

struct IdNode {
    int id;
    IdNode* next;
};

void addId(IdNode*& head, int id);
bool hasId(IdNode* head, int id);
void removeId(IdNode*& head, int id);
void clearIds(IdNode*& head);
int countIds(IdNode* head);
