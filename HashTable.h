#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>
#include <vector>

struct WordEntry {
    std::string word;
    int frequency;
};

/*
 * HashTable stores dictionary words using open addressing and linear probing.
 * Empty, occupied, and deleted slots are kept separate so deleting one word
 * does not break a later search in the same probe sequence.
 */
class HashTable {
private:
    struct Slot {
        WordEntry entry;
        int state; // 0 = empty, 1 = occupied, 2 = deleted
    };

    Slot* table;
    int tableSize;
    int wordCount;
    long long totalCollisions;
    long long totalSearchProbes;
    long long successfulSearches;
    int maximumSearchProbes;

    int hashFunction(const std::string& word) const;
    void resizeTable();

public:
    HashTable();
    ~HashTable();

    HashTable(const HashTable& other);
    HashTable& operator=(const HashTable& other);

    bool insert(const std::string& word, int frequency);
    WordEntry* find(const std::string& word);
    const WordEntry* find(const std::string& word) const;
    bool remove(const std::string& word);
    bool changeWord(const std::string& oldWord, const std::string& newWord);
    std::vector<WordEntry> getAllWords() const;

    int getWordCount() const;
    int getTableSize() const;
    double getLoadFactor() const;
    long long getTotalCollisions() const;
    double getAverageSearchProbes() const;
    int getMaximumSearchProbes() const;
};

#endif
