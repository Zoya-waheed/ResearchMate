#include "ResearchMate.h"
#include <iostream>
#include <fstream>
#include <cstdlib>

void ResearchMate::printList(int ids[], int n) {
    if (n == 0) {
        cout << "  Nothing found." << endl;
        return;
    }
    for (int i = 0; i < n; i++) {
        Paper* p = table.findById(ids[i]);
        if (p != NULL) printPaperShort(*p);
    }
}

bool ResearchMate::addPaper(Paper p) {
    if (p.title == "") return false;
    if (!table.addPaper(p)) return false;

    graph.addNode(p.id);
    for (int i = 0; i < p.tagCount; i++) {
        IdNode* cur = tags.getIds(p.tags[i]);
        while (cur != NULL) {
            graph.addEdge(p.id, cur->id);
            cur = cur->next;
        }
    }
    tags.addPaper(p);
    years.insertPaper(p.year, p.id);
    return true;
}

bool ResearchMate::removePaper(int id) {
    Paper* p = table.findById(id);
    if (p == NULL) return false;

    Paper copy = *p;
    tags.removePaper(copy);
    years.removePaper(copy.year, id);
    graph.removeNode(id);
    table.removePaper(id);
    return true;
}

void ResearchMate::showPaper(int id) {
    Paper* p = table.findById(id);
    if (p == NULL) {
        cout << "  Paper not found." << endl;
        return;
    }
    printPaper(*p);
}

void ResearchMate::showAll() {
    int ids[MAX_PAPERS];
    int n = table.getAllIds(ids);
    cout << "Total papers: " << n << endl;
    printList(ids, n);
}

void ResearchMate::searchTitle(string word) {
    int ids[MAX_PAPERS];
    int n = table.searchTitle(word, ids);
    printList(ids, n);
}

int ResearchMate::loadFromFile(string fileName) {
    ifstream file(fileName.c_str());
    if (!file.is_open()) return 0;

    int loaded = 0;
    string line;
    while (getline(file, line)) {
        line = trim(line);
        if (line == "" || line[0] == '#') continue;

        Paper p;
        p.id = atoi(cutField(line, '|').c_str());
        p.title = trim(cutField(line, '|'));
        p.author = trim(cutField(line, '|'));
        p.year = atoi(cutField(line, '|').c_str());
        p.citations = atoi(cutField(line, '|').c_str());
        parseTags(p, line);

        if (addPaper(p)) loaded++;
    }
    file.close();
    return loaded;
}

void ResearchMate::showByTag(string tag) {
    int ids[MAX_PAPERS];
    int n = 0;
    IdNode* cur = tags.getIds(tag);
    while (cur != NULL) {
        ids[n] = cur->id;
        n++;
        cur = cur->next;
    }
    printList(ids, n);
}

void ResearchMate::showAllTags() {
    string list[MAX_ALL_TAGS];
    int n = tags.getAllTags(list);
    if (n == 0) {
        cout << "  No tags yet." << endl;
        return;
    }
    for (int i = 0; i < n; i++) {
        cout << "  " << list[i] << " (" << countIds(tags.getIds(list[i])) << ")" << endl;
    }
}

void ResearchMate::showYearRange(int low, int high) {
    if (low > high) {
        int temp = low;
        low = high;
        high = temp;
    }
    int ids[MAX_PAPERS];
    int n = years.getInRange(low, high, ids);
    printList(ids, n);
}

void ResearchMate::showTimeline() {
    showYearRange(0, 99999);
}

int ResearchMate::addConnection(int a, int b) {
    if (table.findById(a) == NULL || table.findById(b) == NULL) return 1;
    if (!graph.addEdge(a, b)) return 2;
    return 0;
}

void ResearchMate::showConnections(int id) {
    if (!graph.hasNode(id)) {
        cout << "  Paper not found." << endl;
        return;
    }
    int ids[MAX_PAPERS];
    int n = 0;
    IdNode* cur = graph.getNeighbors(id);
    while (cur != NULL) {
        ids[n] = cur->id;
        n++;
        cur = cur->next;
    }
    printList(ids, n);
}

void ResearchMate::showNearby(int id, int maxLevel) {
    if (!graph.hasNode(id)) {
        cout << "  Paper not found." << endl;
        return;
    }
    int ids[MAX_PAPERS];
    int levels[MAX_PAPERS];
    int n = graph.getNearby(id, maxLevel, ids, levels);
    if (n == 0) {
        cout << "  No nearby papers." << endl;
        return;
    }
    for (int i = 0; i < n; i++) {
        Paper* p = table.findById(ids[i]);
        cout << "  Level " << levels[i] << ":";
        printPaperShort(*p);
    }
}

void ResearchMate::showPath(int from, int to) {
    int path[MAX_PAPERS + 1];
    int n = graph.shortestPath(from, to, path);
    if (n == 0) {
        cout << "  No path between these papers." << endl;
        return;
    }
    for (int i = 0; i < n; i++) {
        Paper* p = table.findById(path[i]);
        printPaperShort(*p);
        if (i < n - 1) cout << "      |" << endl;
    }
    cout << "  Links: " << n - 1 << endl;
}

void ResearchMate::showCluster(int id) {
    int ids[MAX_PAPERS + 1];
    int n = graph.getCluster(id, ids);
    if (n == 0) {
        cout << "  Paper not found." << endl;
        return;
    }
    cout << "  Papers in this research area: " << n << endl;
    printList(ids, n);
}

void ResearchMate::showClusterCount() {
    cout << "  Separate research groups: " << graph.countClusters() << endl;
}

int ResearchMate::topCited(int n, int ids[]) {
    int all[MAX_PAPERS];
    int total = table.getAllIds(all);

    MaxHeap heap;
    for (int i = 0; i < total; i++) {
        Paper* p = table.findById(all[i]);
        heap.push(p->id, p->citations);
    }

    int count = 0;
    HeapItem item;
    while (count < n && heap.pop(item)) {
        ids[count] = item.id;
        count++;
    }
    return count;
}

int ResearchMate::recommendIds(int id, int ids[], int shared[], int levels[], int scores[], int maxCount) {
    Paper* source = table.findById(id);
    if (source == NULL) return 0;

    int nearIds[MAX_PAPERS];
    int nearLevels[MAX_PAPERS];
    int levelOf[MAX_PAPERS + 1];
    int n = graph.getNearby(id, 2, nearIds, nearLevels);

    MaxHeap heap;
    for (int i = 0; i < n; i++) {
        Paper* p = table.findById(nearIds[i]);
        int cites = p->citations;
        if (cites > 99999) cites = 99999;
        int score = sharedTags(*source, *p) * 1000000 + (3 - nearLevels[i]) * 100000 + cites;
        levelOf[p->id] = nearLevels[i];
        heap.push(p->id, score);
    }

    int count = 0;
    HeapItem item;
    while (count < maxCount && heap.pop(item)) {
        Paper* p = table.findById(item.id);
        ids[count] = item.id;
        shared[count] = sharedTags(*source, *p);
        levels[count] = levelOf[item.id];
        scores[count] = item.score;
        count++;
    }
    return count;
}

void ResearchMate::showTopCited(int n) {
    int ids[MAX_PAPERS];
    int count = topCited(n, ids);
    for (int i = 0; i < count; i++) {
        Paper* p = table.findById(ids[i]);
        cout << "  #" << i + 1 << " ";
        printPaperShort(*p);
    }
}

void ResearchMate::recommend(int id) {
    if (table.findById(id) == NULL) {
        cout << "  Paper not found." << endl;
        return;
    }
    int ids[5], shared[5], levels[5], scores[5];
    int count = recommendIds(id, ids, shared, levels, scores, 5);
    if (count == 0) {
        cout << "  No recommendations. This paper has no connections yet." << endl;
        return;
    }
    for (int i = 0; i < count; i++) {
        Paper* p = table.findById(ids[i]);
        cout << "  #" << i + 1 << " ";
        printPaperShort(*p);
        cout << "      shared tags: " << shared[i] << endl;
    }
}
