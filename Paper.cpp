#include "Paper.h"
#include <iostream>
#include <cctype>

void printPaper(const Paper& p) {
    cout << "[" << p.id << "] " << p.title << " (" << p.year << ")" << endl;
    cout << "    Author: " << p.author << " | Citations: " << p.citations << endl;
    cout << "    Tags: ";
    for (int i = 0; i < p.tagCount; i++) {
        cout << p.tags[i];
        if (i < p.tagCount - 1) cout << ", ";
    }
    cout << endl;
}

void printPaperShort(const Paper& p) {
    cout << "  [" << p.id << "] " << p.title << " (" << p.year << ") - "
         << p.citations << " citations" << endl;
}

bool paperHasTag(const Paper& p, string tag) {
    tag = toLower(tag);
    for (int i = 0; i < p.tagCount; i++) {
        if (p.tags[i] == tag) return true;
    }
    return false;
}

int sharedTags(const Paper& a, const Paper& b) {
    int count = 0;
    for (int i = 0; i < a.tagCount; i++) {
        if (paperHasTag(b, a.tags[i])) count++;
    }
    return count;
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
    return s;
}

string trim(string s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) start++;
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) end--;
    return s.substr(start, end - start);
}

string cutField(string& line, char sep) {
    string field;
    size_t pos = line.find(sep);
    if (pos == string::npos) {
        field = line;
        line = "";
    } else {
        field = line.substr(0, pos);
        line = line.substr(pos + 1);
    }
    return field;
}

void parseTags(Paper& p, string tagLine) {
    p.tagCount = 0;
    while (tagLine != "" && p.tagCount < MAX_TAGS) {
        string t = trim(cutField(tagLine, ','));
        if (t != "") {
            p.tags[p.tagCount] = toLower(t);
            p.tagCount++;
        }
    }
}
