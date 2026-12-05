#include "YearTree.h"

YearTree::YearTree() {
    root = NULL;
}

YearTree::~YearTree() {
    freeTree(root);
}

void YearTree::freeTree(YearNode* node) {
    if (node == NULL) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

YearNode* YearTree::insertNode(YearNode* node, int year, int id) {
    if (node == NULL) {
        YearNode* n = new YearNode;
        n->year = year;
        n->id = id;
        n->left = NULL;
        n->right = NULL;
        return n;
    }
    if (year < node->year) node->left = insertNode(node->left, year, id);
    else node->right = insertNode(node->right, year, id);
    return node;
}

YearNode* YearTree::removeNode(YearNode* node, int year, int id) {
    if (node == NULL) return NULL;

    if (year < node->year) {
        node->left = removeNode(node->left, year, id);
    } else if (year > node->year) {
        node->right = removeNode(node->right, year, id);
    } else if (node->id != id) {
        node->right = removeNode(node->right, year, id);
    } else {
        if (node->left == NULL) {
            YearNode* r = node->right;
            delete node;
            return r;
        }
        if (node->right == NULL) {
            YearNode* l = node->left;
            delete node;
            return l;
        }
        YearNode* s = node->right;
        while (s->left != NULL) s = s->left;
        node->year = s->year;
        node->id = s->id;
        node->right = removeNode(node->right, s->year, s->id);
    }
    return node;
}

void YearTree::collect(YearNode* node, int low, int high, int out[], int& n) {
    if (node == NULL) return;
    if (low < node->year) collect(node->left, low, high, out, n);
    if (node->year >= low && node->year <= high) {
        out[n] = node->id;
        n++;
    }
    if (high >= node->year) collect(node->right, low, high, out, n);
}

void YearTree::insertPaper(int year, int id) {
    root = insertNode(root, year, id);
}

void YearTree::removePaper(int year, int id) {
    root = removeNode(root, year, id);
}

int YearTree::getInRange(int low, int high, int out[]) {
    int n = 0;
    collect(root, low, high, out, n);
    return n;
}

string YearTree::nodeJson(YearNode* node) {
    if (node == NULL) return "null";
    return "{\"year\":" + to_string(node->year) + ",\"id\":" + to_string(node->id) +
           ",\"left\":" + nodeJson(node->left) + ",\"right\":" + nodeJson(node->right) + "}";
}

string YearTree::toJson() {
    return nodeJson(root);
}
