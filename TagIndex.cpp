#include "TagIndex.h"

TagIndex::TagIndex() {
    for (int i = 0; i < TAG_TABLE_SIZE; i++) buckets[i] = NULL;
}

TagIndex::~TagIndex() {
    for (int i = 0; i < TAG_TABLE_SIZE; i++) {
        TagNode* cur = buckets[i];
        while (cur != NULL) {
            TagNode* next = cur->next;
            clearIds(cur->ids);
            delete cur;
            cur = next;
        }
    }
}

int TagIndex::hashFn(string tag) {
    int h = 0;
    for (size_t i = 0; i < tag.size(); i++) {
        h = (h * 31 + tag[i]) % TAG_TABLE_SIZE;
    }
    return h;
}

TagNode* TagIndex::findTag(string tag) {
    TagNode* cur = buckets[hashFn(tag)];
    while (cur != NULL) {
        if (cur->tag == tag) return cur;
        cur = cur->next;
    }
    return NULL;
}

void TagIndex::addPaper(const Paper& p) {
    for (int i = 0; i < p.tagCount; i++) {
        string tag = p.tags[i];
        TagNode* node = findTag(tag);
        if (node == NULL) {
            node = new TagNode;
            node->tag = tag;
            node->ids = NULL;
            int index = hashFn(tag);
            node->next = buckets[index];
            buckets[index] = node;
        }
        addId(node->ids, p.id);
    }
}

void TagIndex::removePaper(const Paper& p) {
    for (int i = 0; i < p.tagCount; i++) {
        TagNode* node = findTag(p.tags[i]);
        if (node != NULL) removeId(node->ids, p.id);
    }
}

IdNode* TagIndex::getIds(string tag) {
    TagNode* node = findTag(toLower(tag));
    if (node == NULL) return NULL;
    return node->ids;
}

int TagIndex::getAllTags(string out[]) {
    int n = 0;
    for (int i = 0; i < TAG_TABLE_SIZE; i++) {
        TagNode* cur = buckets[i];
        while (cur != NULL) {
            if (cur->ids != NULL && n < MAX_ALL_TAGS) {
                out[n] = cur->tag;
                n++;
            }
            cur = cur->next;
        }
    }
    return n;
}

int TagIndex::bucketOf(string tag) {
    return hashFn(tag);
}
