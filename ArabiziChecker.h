#ifndef ARABIZICHECKER_H
#define ARABIZICHECKER_H

#include "Dictionary.h"
#include <string>
#include <vector>

/*
 * ArabiziChecker checks tokens, finds spelling variants, ranks suggestions,
 * and provides autocomplete. It uses Dictionary rather than storing words
 * itself, so all lookup and learning changes go through one data structure.
 */
class ArabiziChecker {
private:
    Dictionary* dictionary;

    std::string cleanToken(const std::string& token) const;
    std::string variantKey(const std::string& word) const;
    bool areVariants(const std::string& first, const std::string& second) const;
    int editDistance(const std::string& a, const std::string& b) const;
    std::string findVariant(const std::string& word) const;
    std::vector<std::string> getSuggestions(const std::string& word) const;

public:
    explicit ArabiziChecker(Dictionary* dictionary);

    void checkSentence(const std::string& sentence);
    void checkTextFile(const std::string& fileName);
    void autocomplete(const std::string& prefix) const;
};

#endif
