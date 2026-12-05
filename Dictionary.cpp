#include "Dictionary.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

static std::string trimText(const std::string& text) {
    size_t start = text.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = text.find_last_not_of(" \t\r\n");
    return text.substr(start, end - start + 1);
}

static std::string lowerText(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.length(); i++)
        result[i] = (char)std::tolower((unsigned char)result[i]);
    return result;
}

bool Dictionary::loadFromFile(const std::string& fileName) {
    std::ifstream file(fileName.c_str());
    if (!file.is_open()) return false;

    std::string line;
    while (std::getline(file, line)) {
        line = trimText(line);
        if (line.empty() || line[0] == '#') continue;

        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;

        std::string word = lowerText(trimText(line.substr(0, tab)));
        std::string frequencyText = trimText(line.substr(tab + 1));
        if (word.empty() || frequencyText.empty()) continue;

        std::stringstream converter(frequencyText);
        int frequency;
        char extra;
        if (!(converter >> frequency) || (converter >> extra)) continue;
        if (frequency < 1 || frequency > 1000000) continue;

        // The program tokenizes alphanumeric words, so file entries must match.
        bool valid = true;
        for (size_t i = 0; i < word.length(); i++) {
            if (!std::isalnum((unsigned char)word[i])) valid = false;
        }
        if (valid) words.insert(word, frequency);
    }
    return true;
}

bool Dictionary::saveToFile(const std::string& fileName) const {
    std::ofstream file(fileName.c_str());
    if (!file.is_open()) return false;

    file << "# Preferred spelling<TAB>frequency\n";
    file << "# Frequency is a learned relative score from 1 to 5 and may grow.\n";
    std::vector<WordEntry> all = words.getAllWords();
    std::sort(all.begin(), all.end(),
        [](const WordEntry& a, const WordEntry& b) { return a.word < b.word; });

    for (size_t i = 0; i < all.size(); i++)
        file << all[i].word << '\t' << all[i].frequency << '\n';
    return true;
}

bool Dictionary::addWord(const std::string& word, int frequency) {
    if (word.empty() || frequency < 1 || frequency > 1000000) return false;
    std::string cleaned = lowerText(word);
    for (size_t i = 0; i < cleaned.length(); i++) {
        if (!std::isalnum((unsigned char)cleaned[i])) return false;
    }
    return words.insert(cleaned, frequency);
}

bool Dictionary::deleteWord(const std::string& word) {
    return words.remove(lowerText(word));
}

bool Dictionary::changePreferredSpelling(const std::string& oldWord,
                                         const std::string& newWord) {
    std::string cleaned = lowerText(newWord);
    if (cleaned.empty()) return false;
    for (size_t i = 0; i < cleaned.length(); i++) {
        if (!std::isalnum((unsigned char)cleaned[i])) return false;
    }
    return words.changeWord(lowerText(oldWord), cleaned);
}

WordEntry* Dictionary::findWord(const std::string& word) {
    return words.find(lowerText(word));
}
const WordEntry* Dictionary::findWord(const std::string& word) const {
    return words.find(lowerText(word));
}

void Dictionary::increaseFrequency(const std::string& word) {
    WordEntry* entry = findWord(word);
    if (entry != nullptr && entry->frequency < 1000000) entry->frequency++;
}

std::vector<WordEntry> Dictionary::getAllWords() const {
    return words.getAllWords();
}
HashTable& Dictionary::getHashTable() { return words; }
