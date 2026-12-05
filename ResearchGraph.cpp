#include "ResearchGraph.h"

ResearchGraph::ResearchGraph() {
    for (int i = 0; i <= MAX_PAPERS; i++) {
        adj[i] = NULL;
        exists[i] = false;
    }
}

ResearchGraph::~ResearchGraph() {
    for (int i = 0; i <= MAX_PAPERS; i++) clearIds(adj[i]);
}

void ResearchGraph::addNode(int id) {
    if (id < 1 || id > MAX_PAPERS) return;
    exists[id] = true;
}

bool ResearchGraph::hasNode(int id) {
    if (id < 1 || id > MAX_PAPERS) return false;
    return exists[id];
}

void ResearchGraph::removeNode(int id) {
    if (!hasNode(id)) return;
    IdNode* cur = adj[id];
    while (cur != NULL) {
        removeId(adj[cur->id], id);
        cur = cur->next;
    }
    clearIds(adj[id]);
    exists[id] = false;
}

bool ResearchGraph::hasEdge(int a, int b) {
    if (!hasNode(a) || !hasNode(b)) return false;
    return hasId(adj[a], b);
}

bool ResearchGraph::addEdge(int a, int b) {
    if (!hasNode(a) || !hasNode(b)) return false;
    if (a == b) return false;
    if (hasEdge(a, b)) return false;
    addId(adj[a], b);
    addId(adj[b], a);
    return true;
}

IdNode* ResearchGraph::getNeighbors(int id) {
    if (!hasNode(id)) return NULL;
    return adj[id];
}

// BFS: papers within maxLevel links of start
int ResearchGraph::getNearby(int start, int maxLevel, int out[], int levels[]) {
    if (!hasNode(start)) return 0;

    bool visited[MAX_PAPERS + 1];
    int level[MAX_PAPERS + 1];
    int queue[MAX_PAPERS + 1];
    for (int i = 0; i <= MAX_PAPERS; i++) {
        visited[i] = false;
        level[i] = 0;
    }

    int head = 0;
    int tail = 0;
    int found = 0;
    queue[tail] = start;
    tail++;
    visited[start] = true;

    while (head < tail) {
        int cur = queue[head];
        head++;
        if (level[cur] >= maxLevel) continue;

        IdNode* n = adj[cur];
        while (n != NULL) {
            if (!visited[n->id]) {
                visited[n->id] = true;
                level[n->id] = level[cur] + 1;
                queue[tail] = n->id;
                tail++;
                out[found] = n->id;
                levels[found] = level[n->id];
                found++;
            }
            n = n->next;
        }
    }
    return found;
}

// BFS: shortest path, returns number of papers in the path (0 = no path)
int ResearchGraph::shortestPath(int from, int to, int path[]) {
    if (!hasNode(from) || !hasNode(to)) return 0;

    bool visited[MAX_PAPERS + 1];
    int parent[MAX_PAPERS + 1];
    int queue[MAX_PAPERS + 1];
    for (int i = 0; i <= MAX_PAPERS; i++) {
        visited[i] = false;
        parent[i] = 0;
    }

    int head = 0;
    int tail = 0;
    queue[tail] = from;
    tail++;
    visited[from] = true;

    while (head < tail && !visited[to]) {
        int cur = queue[head];
        head++;
        IdNode* n = adj[cur];
        while (n != NULL) {
            if (!visited[n->id]) {
                visited[n->id] = true;
                parent[n->id] = cur;
                queue[tail] = n->id;
                tail++;
            }
            n = n->next;
        }
    }

    if (!visited[to]) return 0;

    int temp[MAX_PAPERS + 1];
    int len = 0;
    int cur = to;
    while (cur != 0) {
        temp[len] = cur;
        len++;
        cur = parent[cur];
    }
    for (int i = 0; i < len; i++) path[i] = temp[len - 1 - i];
    return len;
}

void ResearchGraph::dfs(int node, bool visited[], int out[], int& n) {
    visited[node] = true;
    out[n] = node;
    n++;
    IdNode* cur = adj[node];
    while (cur != NULL) {
        if (!visited[cur->id]) dfs(cur->id, visited, out, n);
        cur = cur->next;
    }
}

// DFS: every paper connected to start
int ResearchGraph::getCluster(int start, int out[]) {
    if (!hasNode(start)) return 0;
    bool visited[MAX_PAPERS + 1];
    for (int i = 0; i <= MAX_PAPERS; i++) visited[i] = false;
    int n = 0;
    dfs(start, visited, out, n);
    return n;
}

// DFS: number of separate research groups
int ResearchGraph::countClusters() {
    bool visited[MAX_PAPERS + 1];
    int temp[MAX_PAPERS + 1];
    for (int i = 0; i <= MAX_PAPERS; i++) visited[i] = false;
    int clusters = 0;
    for (int i = 1; i <= MAX_PAPERS; i++) {
        if (exists[i] && !visited[i]) {
            int n = 0;
            dfs(i, visited, temp, n);
            clusters++;
        }
    }
    return clusters;
}
