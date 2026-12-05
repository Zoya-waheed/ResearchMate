#pragma once
#include "ResearchMate.h"

const int MAX_PARAMS = 16;

struct Params {
    string keys[MAX_PARAMS];
    string values[MAX_PARAMS];
    int count;

    Params() { count = 0; }
    void parse(string text);
    string get(string key);
    int getInt(string key, int fallback);
};

string handleApi(ResearchMate& app, string path, Params& params, int& status);
