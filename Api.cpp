#include "Api.h"
#include <cstdlib>

static int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static string urlDecode(string s) {
    string out = "";
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size()) {
            out += (char)(hexValue(s[i + 1]) * 16 + hexValue(s[i + 2]));
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

void Params::parse(string text) {
    while (text != "" && count < MAX_PARAMS) {
        string pair = cutField(text, '&');
        string key = cutField(pair, '=');
        if (key == "") continue;
        keys[count] = urlDecode(key);
        values[count] = urlDecode(pair);
        count++;
    }
}

string Params::get(string key) {
    for (int i = 0; i < count; i++) {
        if (keys[i] == key) return values[i];
    }
    return "";
}

int Params::getInt(string key, int fallback) {
    string v = get(key);
    if (v == "") return fallback;
    return atoi(v.c_str());
}

static string jsonText(string s) {
    string out = "\"";
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if ((unsigned char)c < 32) out += ' ';
        else out += c;
    }
    return out + "\"";
}

static string idsJson(int ids[], int n) {
    string out = "[";
    for (int i = 0; i < n; i++) {
        if (i > 0) out += ",";
        out += to_string(ids[i]);
    }
    return out + "]";
}

static string neighborsJson(ResearchMate& app, int id) {
    string out = "[";
    IdNode* cur = app.getGraph().getNeighbors(id);
    while (cur != NULL) {
        out += to_string(cur->id);
        if (cur->next != NULL) out += ",";
        cur = cur->next;
    }
    return out + "]";
}

static string paperJson(ResearchMate& app, const Paper& p) {
    string out = "{\"id\":" + to_string(p.id);
    out += ",\"title\":" + jsonText(p.title);
    out += ",\"author\":" + jsonText(p.author);
    out += ",\"year\":" + to_string(p.year);
    out += ",\"citations\":" + to_string(p.citations);
    out += ",\"tags\":[";
    for (int i = 0; i < p.tagCount; i++) {
        if (i > 0) out += ",";
        out += jsonText(p.tags[i]);
    }
    out += "],\"neighbors\":" + neighborsJson(app, p.id) + "}";
    return out;
}

static string errorJson(string message, int& status, int code) {
    status = code;
    return "{\"error\":" + jsonText(message) + "}";
}

string handleApi(ResearchMate& app, string path, Params& params, int& status) {
    status = 200;
    PaperTable& table = app.getTable();
    ResearchGraph& graph = app.getGraph();
    int ids[MAX_PAPERS + 1];
    int levels[MAX_PAPERS + 1];

    if (path == "/api/papers") {
        int n = table.getAllIds(ids);
        string out = "[";
        for (int i = 0; i < n; i++) {
            if (i > 0) out += ",";
            out += paperJson(app, *table.findById(ids[i]));
        }
        return out + "]";
    }

    if (path == "/api/search") {
        int n = table.searchTitle(params.get("q"), ids);
        return idsJson(ids, n);
    }

    if (path == "/api/add") {
        Paper p;
        p.id = params.getInt("id", 0);
        p.title = trim(params.get("title"));
        p.author = trim(params.get("author"));
        p.year = params.getInt("year", 0);
        p.citations = params.getInt("citations", 0);
        parseTags(p, params.get("tags"));

        if (p.id < 1 || p.id > MAX_PAPERS) return errorJson("ID must be between 1 and 100.", status, 400);
        if (table.findById(p.id) != NULL) return errorJson("That ID is already used.", status, 400);
        if (p.title == "") return errorJson("Title is required.", status, 400);
        if (table.getCount() >= MAX_PAPERS) return errorJson("Library is full (100 papers).", status, 400);
        if (p.year < 1000 || p.year > 2100) return errorJson("Enter a valid year.", status, 400);
        if (p.author == "") p.author = "Unknown";

        app.addPaper(p);
        return "{\"ok\":true}";
    }

    if (path == "/api/remove") {
        if (!app.removePaper(params.getInt("id", 0))) return errorJson("Paper not found.", status, 404);
        return "{\"ok\":true}";
    }

    if (path == "/api/connect") {
        int result = app.addConnection(params.getInt("a", 0), params.getInt("b", 0));
        if (result == 1) return errorJson("One of the papers does not exist.", status, 404);
        if (result == 2) return errorJson("Already connected (or same paper).", status, 400);
        return "{\"ok\":true}";
    }

    if (path == "/api/tags") {
        string list[MAX_ALL_TAGS];
        int n = app.getTags().getAllTags(list);
        string out = "[";
        for (int i = 0; i < n; i++) {
            if (i > 0) out += ",";
            int count = 0;
            IdNode* cur = app.getTags().getIds(list[i]);
            while (cur != NULL) {
                ids[count] = cur->id;
                count++;
                cur = cur->next;
            }
            out += "{\"tag\":" + jsonText(list[i]) + ",\"bucket\":" + to_string(app.getTags().bucketOf(list[i]));
            out += ",\"ids\":" + idsJson(ids, count) + "}";
        }
        return out + "]";
    }

    if (path == "/api/timeline") {
        int n = app.getYears().getInRange(params.getInt("from", 0), params.getInt("to", 99999), ids);
        return idsJson(ids, n);
    }

    if (path == "/api/graph") {
        int n = table.getAllIds(ids);
        string edges = "[";
        bool first = true;
        for (int i = 0; i < n; i++) {
            IdNode* cur = graph.getNeighbors(ids[i]);
            while (cur != NULL) {
                if (cur->id > ids[i]) {
                    if (!first) edges += ",";
                    edges += "[" + to_string(ids[i]) + "," + to_string(cur->id) + "]";
                    first = false;
                }
                cur = cur->next;
            }
        }
        edges += "]";
        return "{\"nodes\":" + idsJson(ids, n) + ",\"edges\":" + edges +
               ",\"groups\":" + to_string(graph.countClusters()) + "}";
    }

    if (path == "/api/nearby") {
        int n = graph.getNearby(params.getInt("id", 0), params.getInt("level", 1), ids, levels);
        string out = "[";
        for (int i = 0; i < n; i++) {
            if (i > 0) out += ",";
            out += "{\"id\":" + to_string(ids[i]) + ",\"level\":" + to_string(levels[i]) + "}";
        }
        return out + "]";
    }

    if (path == "/api/path") {
        int n = graph.shortestPath(params.getInt("from", 0), params.getInt("to", 0), ids);
        return "{\"path\":" + idsJson(ids, n) + "}";
    }

    if (path == "/api/cluster") {
        int n = graph.getCluster(params.getInt("id", 0), ids);
        return idsJson(ids, n);
    }

    if (path == "/api/top") {
        int n = app.topCited(params.getInt("n", 5), ids);
        return idsJson(ids, n);
    }

    if (path == "/api/recommend") {
        int shared[MAX_PAPERS + 1];
        int scores[MAX_PAPERS + 1];
        int n = app.recommendIds(params.getInt("id", 0), ids, shared, levels, scores, 5);
        string out = "[";
        for (int i = 0; i < n; i++) {
            if (i > 0) out += ",";
            out += "{\"id\":" + to_string(ids[i]) + ",\"shared\":" + to_string(shared[i]);
            out += ",\"level\":" + to_string(levels[i]) + ",\"score\":" + to_string(scores[i]) + "}";
        }
        return out + "]";
    }

    if (path == "/api/inspect") {
        string hash = "[";
        for (int b = 0; b < TABLE_SIZE; b++) {
            int n = table.getBucketIds(b, ids);
            if (b > 0) hash += ",";
            hash += idsJson(ids, n);
        }
        hash += "]";

        int total = table.getAllIds(ids);
        MaxHeap heap;
        for (int i = 0; i < total; i++) heap.push(ids[i], table.findById(ids[i])->citations);
        HeapItem items[MAX_PAPERS];
        int count = heap.getItems(items);
        string heapJson = "[";
        for (int i = 0; i < count; i++) {
            if (i > 0) heapJson += ",";
            heapJson += "{\"id\":" + to_string(items[i].id) + ",\"score\":" + to_string(items[i].score) + "}";
        }
        heapJson += "]";

        return "{\"hash\":" + hash + ",\"bst\":" + app.getYears().toJson() + ",\"heap\":" + heapJson + "}";
    }

    return errorJson("Unknown API route.", status, 404);
}
