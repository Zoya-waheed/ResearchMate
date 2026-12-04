#pragma once
#include <string>
using namespace std;

const int MAX_TAGS = 5;
const int MAX_PAPERS = 100;

struct Paper {
    int id;
    string title;
    string author;
    int year;
    int citations;
    string tags[MAX_TAGS];
    int tagCount;

    Paper() {
        id = 0;
        year = 0;
        citations = 0;
        tagCount = 0;
    }
};

void printPaper(const Paper& p);
void printPaperShort(const Paper& p);
bool paperHasTag(const Paper& p, string tag);
int sharedTags(const Paper& a, const Paper& b);

string toLower(string s);
string trim(string s);
string cutField(string& line, char sep);
void parseTags(Paper& p, string tagLine);
