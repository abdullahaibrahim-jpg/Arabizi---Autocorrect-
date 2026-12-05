#ifndef DICTIONARY_H
#define DICTIONARY_H

#include "HashTable.h"
#include <string>
#include <vector>

/*
 * Dictionary handles file loading/saving and the basic word operations.
 * HashTable owns the actual dictionary storage; this class keeps file work
 * separate from spell-checking and the user interface.
 */
class Dictionary {
private:
    HashTable words;

public:
    bool loadFromFile(const std::string& fileName);
    bool saveToFile(const std::string& fileName) const;
    bool addWord(const std::string& word, int frequency);
    bool deleteWord(const std::string& word);
    bool changePreferredSpelling(const std::string& oldWord,
                                 const std::string& newWord);
    WordEntry* findWord(const std::string& word);
    const WordEntry* findWord(const std::string& word) const;
    void increaseFrequency(const std::string& word);
    std::vector<WordEntry> getAllWords() const;
    HashTable& getHashTable();
};

#endif
