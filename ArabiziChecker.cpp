#include "ArabiziChecker.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <cctype>

ArabiziChecker::ArabiziChecker(Dictionary* dictionaryPointer) {
    dictionary = dictionaryPointer;
}

/* Keep only letters and digits; this makes punctuation/capitalization irrelevant. */
std::string ArabiziChecker::cleanToken(const std::string& token) const {
    std::string result;
    for (size_t i = 0; i < token.length(); i++) {
        unsigned char ch = (unsigned char)token[i];
        if (std::isalnum(ch)) result += (char)std::tolower(ch);
    }
    return result;
}

/*
 * Variant rules supported:
 * 1. Vowel spelling alternatives in common words: keda/kida and mesh/mish.
 * 2. Short-vowel omission: mesh/msh and 3ayez/3ayz.
 * 3. Repeated vowels: salam/salaam and shof/shoof.
 * 4. Repeated consonants: ezay/ezzay and repeated-z chat spellings.
 * 5. The digit 7 and letter h can represent the same sound: 7aga/haga.
 *
 * We compare normalized spellings conservatively. We do not remove every
 * vowel, because that can incorrectly match unrelated words such as "after"
 * and "fetar". Only one vowel difference is accepted at a time.
 */
std::string ArabiziChecker::variantKey(const std::string& word) const {
    std::string cleaned = cleanToken(word);
    std::string result;

    for (size_t i = 0; i < cleaned.length(); i++) {
        char ch = cleaned[i];
        if (ch == '7') ch = 'h';
        // Collapse repeated adjacent letters, such as aa, oo, or zz.
        if (!result.empty() && result[result.length() - 1] == ch)
            continue;
        result += ch;
    }
    return result;
}

bool ArabiziChecker::areVariants(const std::string& first,
                                 const std::string& second) const {
    std::string a = variantKey(first);
    std::string b = variantKey(second);
    if (a == b) return true;

    // Avoid treating very short words (for example w/aw) as spelling variants.
    if (a.length() < 3 || b.length() < 3) return false;

    // A single vowel may be inserted or deleted.
    if (a.length() + 1 == b.length() || b.length() + 1 == a.length()) {
        const std::string& longer = (a.length() > b.length()) ? a : b;
        const std::string& shorter = (a.length() > b.length()) ? b : a;
        for (size_t i = 0; i < longer.length(); i++) {
            char ch = longer[i];
            if (ch == 'a' || ch == 'e' || ch == 'i' || ch == 'o' || ch == 'u') {
                std::string reduced = longer.substr(0, i) + longer.substr(i + 1);
                if (reduced == shorter) return true;
            }
        }
    }

    // A few common words have an established e/i spelling alternative.
    // Keep this rule specific so different forms such as enta/enti stay distinct.
    if ((a == "keda" && b == "kida") ||
        (a == "kida" && b == "keda") ||
        (a == "mesh" && b == "mish") ||
        (a == "mish" && b == "mesh")) return true;

    return false;
}

int ArabiziChecker::editDistance(const std::string& a, const std::string& b) const {
    std::vector<std::vector<int> > dp(a.length() + 1,
        std::vector<int>(b.length() + 1, 0));

    for (size_t i = 0; i <= a.length(); i++) dp[i][0] = (int)i;
    for (size_t j = 0; j <= b.length(); j++) dp[0][j] = (int)j;

    for (size_t i = 1; i <= a.length(); i++) {
        for (size_t j = 1; j <= b.length(); j++) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int deletion = dp[i - 1][j] + 1;
            int insertion = dp[i][j - 1] + 1;
            int replacement = dp[i - 1][j - 1] + cost;
            dp[i][j] = std::min(deletion, std::min(insertion, replacement));
        }
    }
    return dp[a.length()][b.length()];
}

std::string ArabiziChecker::findVariant(const std::string& word) const {
    if (variantKey(word).empty()) return "";

    std::vector<WordEntry> all = dictionary->getAllWords();
    std::string best = "";
    int bestDistance = 1000000;
    int bestFrequency = -1;

    for (size_t i = 0; i < all.size(); i++) {
        if (areVariants(word, all[i].word)) {
            int distance = editDistance(cleanToken(word), all[i].word);
            if (distance < bestDistance ||
                (distance == bestDistance && all[i].frequency > bestFrequency) ||
                (distance == bestDistance && all[i].frequency == bestFrequency &&
                 (best.empty() || all[i].word < best))) {
                best = all[i].word;
                bestDistance = distance;
                bestFrequency = all[i].frequency;
            }
        }
    }
    return best;
}

/*
 * Candidates are ranked by edit distance first and frequency second.
 * A smaller spelling distance always wins; when distances are equal, the
 * more common word wins. Candidates must also pass a length-based distance
 * limit, otherwise the program reports no good match.
 */
std::vector<std::string> ArabiziChecker::getSuggestions(const std::string& word) const {
    struct Candidate {
        std::string word;
        int distance;
        int frequency;
    };

    std::vector<WordEntry> all = dictionary->getAllWords();
    std::vector<Candidate> candidates;
    int allowedDistance = (int)word.length() <= 2 ? 0 : 1;
    if ((int)word.length() > 4) allowedDistance = 2;
    if ((int)word.length() >= 10) allowedDistance = 3;

    for (size_t i = 0; i < all.size(); i++) {
        int distance = editDistance(word, all[i].word);
        if (distance <= allowedDistance) {
            Candidate c;
            c.word = all[i].word;
            c.distance = distance;
            c.frequency = all[i].frequency;
            candidates.push_back(c);
        }
    }

    std::sort(candidates.begin(), candidates.end(),
        [](const Candidate& a, const Candidate& b) {
            if (a.distance != b.distance) return a.distance < b.distance;
            if (a.frequency != b.frequency) return a.frequency > b.frequency;
            return a.word < b.word;
        });

    std::vector<std::string> result;
    for (size_t i = 0; i < candidates.size() && i < 3; i++)
        result.push_back(candidates[i].word);
    return result;
}

void ArabiziChecker::checkSentence(const std::string& sentence) {
    std::string token;
    for (size_t i = 0; i <= sentence.length(); i++) {
        char ch = (i < sentence.length()) ? sentence[i] : ' ';
        if (std::isalnum((unsigned char)ch)) {
            token += (char)std::tolower((unsigned char)ch);
        } else if (!token.empty()) {
            WordEntry* exact = dictionary->findWord(token);
            if (exact != nullptr) {
                std::cout << token << " : Correct spelling (" << exact->word << ")\n";
                dictionary->increaseFrequency(exact->word);
            } else {
                std::string variant = findVariant(token);
                if (!variant.empty()) {
                    std::cout << token << " : Variant of " << variant << "\n";
                    dictionary->increaseFrequency(variant);
                } else {
                    std::vector<std::string> suggestions = getSuggestions(token);
                    std::cout << token << " : Unknown";
                    if (suggestions.empty()) {
                        std::cout << " (no reasonable suggestions)\n";
                    } else {
                        std::cout << " - Suggestions: ";
                        for (size_t j = 0; j < suggestions.size(); j++) {
                            if (j > 0) std::cout << ", ";
                            std::cout << suggestions[j];
                        }
                        std::cout << "\n";
                    }
                }
            }
            token.clear();
        }
    }
}

void ArabiziChecker::checkTextFile(const std::string& fileName) {
    std::ifstream file(fileName.c_str());
    if (!file.is_open()) {
        std::cout << "Could not open the text file.\n";
        return;
    }

    std::string line;
    int lineNumber = 1;
    while (std::getline(file, line)) {
        std::cout << "\nSentence/line " << lineNumber << ":\n";
        checkSentence(line);
        lineNumber++;
    }
}

void ArabiziChecker::autocomplete(const std::string& prefix) const {
    std::string start = cleanToken(prefix);
    if (start.length() < 2) {
        std::cout << "Please enter at least two letters or digits.\n";
        return;
    }

    std::vector<WordEntry> all = dictionary->getAllWords();
    std::vector<WordEntry> matches;
    for (size_t i = 0; i < all.size(); i++) {
        if (all[i].word.compare(0, start.length(), start) == 0)
            matches.push_back(all[i]);
    }

    std::sort(matches.begin(), matches.end(),
        [](const WordEntry& a, const WordEntry& b) {
            if (a.frequency != b.frequency) return a.frequency > b.frequency;
            return a.word < b.word;
        });

    if (matches.empty()) {
        std::cout << "No words found for this prefix.\n";
        return;
    }

    std::cout << "Autocomplete results:\n";
    for (size_t i = 0; i < matches.size() && i < 5; i++)
        std::cout << i + 1 << ". " << matches[i].word
                  << " (frequency " << matches[i].frequency << ")\n";
}
