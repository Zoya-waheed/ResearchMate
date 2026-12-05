# Part 1: Paper Storage and Lookup (Hash Table)

**Project:** ResearchMate – AI-Powered Research Paper Explorer
**Data structure:** Hash Table (separate chaining)
**Files:** `Paper.h`, `Paper.cpp`, `PaperTable.h`, `PaperTable.cpp`

---

## 1. What this part does

This is the main storage of the whole project. Every paper is stored here, and every other part (tags, years, graph, heap) only keeps the paper **ID** and comes back to this table to get the full paper.

It must:
- Add a paper
- Remove a paper
- Find a paper by ID (fast)
- Search papers by a word in the title
- List all papers

---

## 2. The Paper

```cpp
struct Paper {
    int id;            // 1 to 100, unique
    string title;
    string author;
    int year;
    int citations;
    string tags[5];    // up to 5 tags, stored in lowercase
    int tagCount;
};
```

---

## 3. How the hash table works

- The table is an array of 31 buckets (`TABLE_SIZE = 31`).
- Each bucket is a **linked list** of `PaperNode`s (separate chaining).
- Hash function: `index = id % 31`
- If two papers land in the same bucket (collision), the new one is added at the front of that bucket's list.

```
buckets[0]  -> NULL
buckets[1]  -> [Paper 32] -> [Paper 1] -> NULL
buckets[2]  -> [Paper 2]  -> NULL
...
buckets[30] -> NULL
```

---

## 4. Functions to implement (`PaperTable`)

| Function | What it does |
|---|---|
| `PaperTable()` | Sets every bucket to `NULL`, count to 0 |
| `~PaperTable()` | Deletes every node in every bucket |
| `hashFn(id)` | Returns `id % TABLE_SIZE` |
| `addPaper(p)` | Rejects bad ID (not 1-100), duplicate ID, or full table. Otherwise adds the node to the front of its bucket |
| `removePaper(id)` | Finds the node in the bucket list, unlinks it, deletes it |
| `findById(id)` | Goes to `buckets[hashFn(id)]` and walks the list. Returns a pointer to the paper or `NULL` |
| `searchTitle(word, out[])` | Walks all buckets, saves IDs of papers whose title contains the word (ignore upper/lower case). Returns how many were found |
| `getAllIds(out[])` | Saves all paper IDs into `out[]`. Returns the count |
| `getCount()` | Returns how many papers are stored |

Helper functions in `Paper.cpp`: `printPaper`, `printPaperShort`, `toLower`, `trim`, `cutField`, `parseTags`.

---

## 5. Rules for this project

- No `vector`, no `<algorithm>`, no templates
- Only arrays, pointers, and linked lists
- Every `new` has a matching `delete` (destructor cleans everything)

---

## 6. Test cases (check these work)

| Test | Expected |
|---|---|
| Add paper with ID 1 | Success |
| Add another paper with ID 1 | Rejected (duplicate) |
| Add paper with ID 0 or 101 | Rejected |
| Add IDs 1 and 32 | Both go in bucket 1, both can be found |
| `findById(32)` | Returns paper 32 |
| `findById(50)` (not added) | `NULL` |
| Remove ID 1 (first in chain) and ID 32 | Both removed correctly |
| `searchTitle("ATTENTION")` | Finds "Attention Is All You Need" |
| Add 100 papers, then 1 more | Rejected (full) |

---

## 7. How it connects to the other parts

- Part 2 (Tag Index) and Part 3 (Year Tree) store only IDs, then call `findById` to print the full paper.
- Part 4 (Graph) uses the same IDs as nodes.
- Part 6 (Heap) calls `getAllIds` then `findById` to read citation counts.

---

## 8. Checklist

- [ ] `Paper` struct and print functions done
- [ ] `addPaper` with all 3 checks
- [ ] `findById` works for chained buckets
- [ ] `removePaper` works for first, middle, and last node in a chain
- [ ] `searchTitle` works with any letter case
- [ ] `getAllIds` and `getCount` done
- [ ] Destructor frees all memory
- [ ] All test cases pass
