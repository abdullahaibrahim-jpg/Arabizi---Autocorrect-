/*
 * CSCE 1101 - Fundamentals of Computing II
 * Assignment 2: Arabizi Autocorrect
 *
 * Team members:
 * - Abdallah Ibrahim, AUC ID: 900231237
 * - Youssef Ahmed, AUC ID: 900231015
 *
 * OVERVIEW:
 * This console program loads an Egyptian Arabizi dictionary from a text file.
 * Dictionary owns file loading and word updates. HashTable stores entries
 * using open addressing and linear probing. ArabiziChecker checks sentences,
 * identifies supported spelling variants, ranks suggestions, and completes
 * prefixes. The menu in main gives the user access to all features.
 *
 * FEATURE MAP:
 * F1 Dictionary: Dictionary::loadFromFile, Dictionary::saveToFile,
 *    data/egyptian_arabizi_dictionary.txt.
 * F2 Hash table: HashTable::hashFunction, insert, find, remove, resizeTable,
 *    getLoadFactor and statistics methods.
 * F3 Variants: ArabiziChecker::variantKey, areVariants, and findVariant.
 * F4 Sentence/file checking: ArabiziChecker::checkSentence and checkTextFile.
 * F5 Suggestions: ArabiziChecker::editDistance and getSuggestions.
 * F6 Autocomplete: ArabiziChecker::autocomplete.
 * F7 Learning: Dictionary::addWord, deleteWord, changePreferredSpelling,
 *    increaseFrequency and saveToFile.
 * F8 Interface/input validation: main menu, readInteger, and readLine.
 *
 * DICTIONARY METHOD (F1):
 * The team-provided AI-assisted list contained 625 entries. We kept 592
 * unique single-token ASCII entries, added 30 common chat/English tokens, and
 * removed four alternate spellings handled by F3, giving 618 entries. Source
 * categories include pronouns, questions, connectors, greetings, verbs, time/place,
 * feelings, food, study/work, social media, and common English chat words.
 * Multiword phrases and mixed Arabic/Latin entries were excluded because this
 * version tokenizes one word at a time. Frequencies 1-5 are editorial estimates:
 * 5 very common, 4 common, 3 moderately common, 2 occasional/context-specific,
 * 1 uncommon. They are not measured message counts.
 *
 * HASH TABLE DESIGN (F2):
 * The hash function processes every character, including digits, and mixes
 * each character with its position. Linear probing checks the next slot when
 * a collision occurs. The table grows above 70% load to limit long clusters.
 * Deletion uses a tombstone so a later item in the same probe sequence remains
 * searchable. The statistics show occupied words, capacity, load factor,
 * insertion collisions, and successful-search probe measurements.
 *
 * SPELLING VARIATIONS (F3):
 * The checker normalizes repeated adjacent characters and treats 7 as h.
 * It also allows one vowel insertion/deletion and selected common vowel
 * alternatives. The five supported kinds are:
 * 1) vowel alternatives: keda/kida and mesh/mish;
 * 2) omitted short vowels: mesh/msh and 3ayez/3ayz;
 * 3) repeated vowels: salam/salaam;
 * 4) repeated consonants: ezay/ezzay (including extra repeated z);
 * 5) digit/letter sound spelling: 7aga/haga.
 * A conservative length rule avoids treating very short words such as w/aw
 * as variants. The dictionary is small enough for a direct scan.
 *
 * SUGGESTION DESIGN (F5):
 * Levenshtein edit distance measures insertions, deletions, and replacements.
 * Candidates farther than a length-based threshold are rejected. Remaining
 * candidates are ranked by edit distance first, then frequency (higher first)
 * when distances tie. At most three suggestions are shown.
 *
 * COMPILING AND RUNNING:
 * From the Arabizi_Autocorrect folder:
 * g++ -std=c++11 main.cpp HashTable.cpp Dictionary.cpp ArabiziChecker.cpp -o ArabiziAutocorrect
 * Then run: ./ArabiziAutocorrect (Windows: ArabiziAutocorrect.exe)
 * Keep the data folder beside the program. The program also accepts a full
 * dictionary path if the default relative path cannot be opened.
 *
 * KNOWN LIMITATIONS:
 * The dictionary is token-based; multiword phrases are not dictionary entries.
 * Variant recognition is rule-based and may occasionally group similar
 * consonant patterns. The frequency values are estimates, not corpus counts.
 *
 * AI USAGE LOG:
 * AI assistance was used to help generate and organize the initial vocabulary
 * list, suggest design ideas, and assist with implementation/debugging.
 * The team reviewed the resulting files and should test and understand the
 * implementation before submission. The separate AI conversation used for
 * generating the word list should be submitted as required by the assignment.
 */

#include "Dictionary.h"
#include "ArabiziChecker.h"
#include <iostream>
#include <string>
#include <sstream>
#include <cctype>

static std::string lowerInput(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.length(); i++)
        result[i] = (char)std::tolower((unsigned char)result[i]);
    return result;
}

static int readInteger(const std::string& prompt, int minimum, int maximum) {
    while (true) {
        std::cout << prompt;
        std::string input;
        if (!std::getline(std::cin, input)) return 0;

        std::stringstream converter(input);
        int value;
        char extra;
        if ((converter >> value) && !(converter >> extra) &&
            value >= minimum && value <= maximum) {
            return value;
        }

        std::cout << "Invalid input. Enter a whole number from "
                  << minimum << " to " << maximum << ".\n";
    }
}

static std::string readLine(const std::string& prompt) {
    std::string value;
    std::cout << prompt;
    std::getline(std::cin, value);
    return value;
}

static void showStatistics(const HashTable& table) {
    std::cout << "\n--- Hash Table Statistics ---\n";
    std::cout << "Number of words: " << table.getWordCount() << "\n";
    std::cout << "Table size: " << table.getTableSize() << "\n";
    std::cout << "Load factor: " << table.getLoadFactor() << "\n";
    std::cout << "Total collisions: " << table.getTotalCollisions() << "\n";
    std::cout << "Average successful-search probes: "
              << table.getAverageSearchProbes() << "\n";
    std::cout << "Maximum successful-search probes: "
              << table.getMaximumSearchProbes() << "\n";
}

int main() {
    Dictionary dictionary;
    std::string dictionaryPath = "data/egyptian_arabizi_dictionary.txt";

    if (!dictionary.loadFromFile(dictionaryPath)) {
        std::cout << "Could not load the default dictionary.\n";
        dictionaryPath = readLine("Enter dictionary file path: ");
        if (!dictionary.loadFromFile(dictionaryPath)) {
            std::cout << "Dictionary could not be opened. Exiting.\n";
            return 1;
        }
    }

    ArabiziChecker checker(&dictionary);
    std::cout << "Loaded " << dictionary.getAllWords().size()
              << " dictionary words.\n";

    bool running = true;
    while (running) {
        std::cout << "\n========== ARABIZI AUTOCORRECT ==========\n";
        std::cout << "1. Check a sentence\n";
        std::cout << "2. Check a text file\n";
        std::cout << "3. Autocomplete a word\n";
        std::cout << "4. Add a dictionary word\n";
        std::cout << "5. Delete a dictionary word\n";
        std::cout << "6. Change preferred spelling\n";
        std::cout << "7. Show hash table statistics\n";
        std::cout << "8. Save dictionary\n";
        std::cout << "0. Save and exit\n";

        int choice = readInteger("Choose an option: ", 0, 8);

        if (choice == 1) {
            std::string sentence = readLine("Enter sentence: ");
            checker.checkSentence(sentence);
        } else if (choice == 2) {
            std::string fileName = readLine("Enter text file path: ");
            checker.checkTextFile(fileName);
        } else if (choice == 3) {
            std::string prefix = readLine("Enter at least two characters: ");
            checker.autocomplete(prefix);
        } else if (choice == 4) {
            std::string word = lowerInput(readLine("Enter new word: "));
            int frequency = readInteger("Enter frequency (1-5): ", 1, 5);
            if (dictionary.findWord(word) != nullptr)
                std::cout << "That word already exists.\n";
            else if (dictionary.addWord(word, frequency))
                std::cout << "Word added.\n";
            else
                std::cout << "Could not add the word. Use letters and digits only.\n";
        } else if (choice == 5) {
            std::string word = lowerInput(readLine("Enter word to delete: "));
            if (dictionary.deleteWord(word)) std::cout << "Word deleted.\n";
            else std::cout << "Word was not found.\n";
        } else if (choice == 6) {
            std::string oldWord = lowerInput(readLine("Current preferred spelling: "));
            std::string newWord = lowerInput(readLine("New preferred spelling: "));
            if (dictionary.changePreferredSpelling(oldWord, newWord))
                std::cout << "Preferred spelling changed.\n";
            else
                std::cout << "Could not change spelling. Check both words and avoid duplicates.\n";
        } else if (choice == 7) {
            showStatistics(dictionary.getHashTable());
        } else if (choice == 8) {
            if (dictionary.saveToFile(dictionaryPath))
                std::cout << "Dictionary saved to " << dictionaryPath << ".\n";
            else
                std::cout << "Could not save dictionary.\n";
        } else if (choice == 0) {
            if (dictionary.saveToFile(dictionaryPath))
                std::cout << "Dictionary saved. Goodbye!\n";
            else
                std::cout << "Could not save dictionary. Goodbye!\n";
            running = false;
        }
    }
    return 0;
}
