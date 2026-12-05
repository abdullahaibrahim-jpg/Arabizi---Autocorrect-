CSCE 1101 - Assignment 2: Arabizi Autocorrect
Team:
- Abdallah Ibrahim (900231237)
- Youssef Ahmed (900231015)
- Add the third registered member and AUC ID here if applicable.

FILES
main.cpp                 Console menu and program entry point
HashTable.h/.cpp        Linear-probing hash table
Dictionary.h/.cpp       Dictionary file loading, saving, and editing
ArabiziChecker.h/.cpp   Sentence checking, variants, suggestions, autocomplete
data/egyptian_arabizi_dictionary.txt
tests/test_sentences.txt

COMPILE
Open a terminal in the Arabizi_Autocorrect folder and run:

g++ -std=c++11 main.cpp HashTable.cpp Dictionary.cpp ArabiziChecker.cpp -o ArabiziAutocorrect

Run on Linux/macOS:
./ArabiziAutocorrect

On Windows (MinGW), compile with:
g++ -std=c++11 main.cpp HashTable.cpp Dictionary.cpp ArabiziChecker.cpp -o ArabiziAutocorrect.exe
Then run:
ArabiziAutocorrect.exe

Keep the data folder in the same project folder as the executable/current working
directory. If the default dictionary path cannot be opened, the program asks
for a dictionary path.

TESTING
Choose option 2 and enter:
tests/test_sentences.txt

IMPORTANT
The original supplied list contained 625 entries. This project uses 618
single-token ASCII entries (592 filtered source entries plus 30 common chat/English additions,
minus four alternate spellings handled by the variant rules).
Multiword phrases and mixed Arabic/Latin entries are excluded because this version checks one alphanumeric token at a time.
The included frequency values are estimates, not measured message counts.

AI POLICY
The assignment requires the AI conversation used to generate the word list to be
submitted as a separate thread. Submit the original word-list generation chat
separately on the course page, as instructed by your professor.
