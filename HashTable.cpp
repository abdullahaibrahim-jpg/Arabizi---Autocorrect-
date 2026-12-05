#include "HashTable.h"
#include <cctype>

HashTable::HashTable() {
    tableSize = 17;
    table = new Slot[tableSize];
    for (int i = 0; i < tableSize; i++) table[i].state = 0;
    wordCount = 0;
    totalCollisions = 0;
    totalSearchProbes = 0;
    successfulSearches = 0;
    maximumSearchProbes = 0;
}

HashTable::~HashTable() {
    delete[] table;
}

HashTable::HashTable(const HashTable& other) {
    tableSize = other.tableSize;
    table = new Slot[tableSize];
    for (int i = 0; i < tableSize; i++) table[i] = other.table[i];
    wordCount = other.wordCount;
    totalCollisions = other.totalCollisions;
    totalSearchProbes = other.totalSearchProbes;
    successfulSearches = other.successfulSearches;
    maximumSearchProbes = other.maximumSearchProbes;
}

HashTable& HashTable::operator=(const HashTable& other) {
    if (this != &other) {
        delete[] table;
        tableSize = other.tableSize;
        table = new Slot[tableSize];
        for (int i = 0; i < tableSize; i++) table[i] = other.table[i];
        wordCount = other.wordCount;
        totalCollisions = other.totalCollisions;
        totalSearchProbes = other.totalSearchProbes;
        successfulSearches = other.successfulSearches;
        maximumSearchProbes = other.maximumSearchProbes;
    }
    return *this;
}

/*
 * The hash mixes every character's byte value with its position.
 * Arabizi contains both letters and digits, so treating all characters as
 * unsigned values keeps digits (2, 3, 5, 7, 8) distinct and avoids negative
 * values. Multiplication spreads nearby character sequences across the table.
 */
int HashTable::hashFunction(const std::string& word) const {
    unsigned long long hash = 5381;
    for (int i = 0; i < (int)word.length(); i++) {
        unsigned char ch = (unsigned char)std::tolower((unsigned char)word[i]);
        hash = hash * 33 + ch + (unsigned long long)(i + 1) * 7;
    }
    return (int)(hash % tableSize);
}

/*
 * The table grows above a 0.70 load factor. This leaves empty slots available
 * for linear probing, keeping clusters and unsuccessful searches manageable.
 * Re-inserting all words also removes old tombstones.
 */
void HashTable::resizeTable() {
    Slot* oldTable = table;
    int oldSize = tableSize;

    tableSize = tableSize * 2 + 1;
    table = new Slot[tableSize];
    for (int i = 0; i < tableSize; i++) table[i].state = 0;
    wordCount = 0;

    for (int i = 0; i < oldSize; i++) {
        if (oldTable[i].state == 1)
            insert(oldTable[i].entry.word, oldTable[i].entry.frequency);
    }
    delete[] oldTable;
}

bool HashTable::insert(const std::string& word, int frequency) {
    if (word.empty()) return false;

    WordEntry* existing = find(word);
    if (existing != nullptr) {
        existing->frequency = frequency;
        return true;
    }

    if ((double)(wordCount + 1) / tableSize > 0.70) resizeTable();

    int index = hashFunction(word);
    int firstDeleted = -1;

    for (int probes = 0; probes < tableSize; probes++) {
        if (table[index].state == 0) {
            int target = (firstDeleted != -1) ? firstDeleted : index;
            table[target].entry.word = word;
            table[target].entry.frequency = frequency;
            table[target].state = 1;
            wordCount++;
            return true;
        }

        if (table[index].state == 2) {
            if (firstDeleted == -1) firstDeleted = index;
        } else {
            totalCollisions++;
        }

        index = (index + 1) % tableSize;
    }

    if (firstDeleted != -1) {
        table[firstDeleted].entry.word = word;
        table[firstDeleted].entry.frequency = frequency;
        table[firstDeleted].state = 1;
        wordCount++;
        return true;
    }
    return false;
}

WordEntry* HashTable::find(const std::string& word) {
    if (word.empty()) return nullptr;
    int index = hashFunction(word);

    for (int probes = 1; probes <= tableSize; probes++) {
        if (table[index].state == 0) return nullptr;

        if (table[index].state == 1 &&
            table[index].entry.word == word) {
            totalSearchProbes += probes;
            successfulSearches++;
            if (probes > maximumSearchProbes) maximumSearchProbes = probes;
            return &table[index].entry;
        }
        index = (index + 1) % tableSize;
    }
    return nullptr;
}

const WordEntry* HashTable::find(const std::string& word) const {
    if (word.empty()) return nullptr;
    int index = hashFunction(word);

    for (int probes = 1; probes <= tableSize; probes++) {
        if (table[index].state == 0) return nullptr;
        if (table[index].state == 1 && table[index].entry.word == word)
            return &table[index].entry;
        index = (index + 1) % tableSize;
    }
    return nullptr;
}

/* A deleted slot becomes a tombstone, not an empty slot, so searches continue. */
bool HashTable::remove(const std::string& word) {
    if (word.empty()) return false;
    int index = hashFunction(word);

    for (int probes = 0; probes < tableSize; probes++) {
        if (table[index].state == 0) return false;
        if (table[index].state == 1 && table[index].entry.word == word) {
            table[index].state = 2;
            wordCount--;
            return true;
        }
        index = (index + 1) % tableSize;
    }
    return false;
}

bool HashTable::changeWord(const std::string& oldWord, const std::string& newWord) {
    WordEntry* oldEntry = find(oldWord);
    if (oldEntry == nullptr || newWord.empty()) return false;
    int oldFrequency = oldEntry->frequency;
    if (oldWord == newWord) return true;
    if (find(newWord) != nullptr) return false;
    remove(oldWord);
    return insert(newWord, oldFrequency);
}

std::vector<WordEntry> HashTable::getAllWords() const {
    std::vector<WordEntry> words;
    for (int i = 0; i < tableSize; i++)
        if (table[i].state == 1) words.push_back(table[i].entry);
    return words;
}

int HashTable::getWordCount() const { return wordCount; }
int HashTable::getTableSize() const { return tableSize; }
double HashTable::getLoadFactor() const {
    return tableSize == 0 ? 0.0 : (double)wordCount / tableSize;
}
long long HashTable::getTotalCollisions() const { return totalCollisions; }
double HashTable::getAverageSearchProbes() const {
    return successfulSearches == 0 ? 0.0 :
        (double)totalSearchProbes / successfulSearches;
}
int HashTable::getMaximumSearchProbes() const { return maximumSearchProbes; }
