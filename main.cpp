// main.cpp
#include <algorithm>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include <chrono>
#include <thread>

using namespace std;

class card {
public:
    int value{};
    string name;
    string suit;

    card() = default;

    card(const string& cSuit, const string& cName, int cValue)
        : value(cValue), name(cName), suit(cSuit) {}

    void setCard(const string& cSuit, const string& cName, int cValue) {
        suit = cSuit;
        name = cName;
        value = cValue;
    }
};


struct pile {
    vector<card> cards;
    int max_cards = 0; // 0 => not set until first card is added

    void clear() {
        cards.clear();
        max_cards = 0;
    }

    bool empty() const { return cards.empty(); }
    int size() const { return static_cast<int>(cards.size()); }
    int maxCards() const { return max_cards; }

    bool canAdd() const {
        if (max_cards == 0) return true;          // first card can be added
        return size() < max_cards;
    }

    bool add(const card& c) {
        if (cards.empty()) {
            // Formula: 13 - first.value + 1
            // Example: value 10 => 13-10+1=4
            if (c.value < 1 || c.value > 13) return false; // guard
            max_cards = 13 - c.value + 1;
        }

        if (!canAdd()) return false;
        cards.push_back(c);
        return true;
    }

    int topCardValue(){
        if(cards.empty()) return 0;
        return cards.front().value;
    }

    void print() const {
        cout << "Pile (" << size() << "/" << max_cards << ")\n";
        for (const auto& c : cards) {
            cout << "  " << c.name << " of " << c.suit << " (value " << c.value << ")\n";
        }
    }
};

static int blackjackValueForRankIndex(int r) {
    // r: 0..12 => A,2,...,10,J,Q,K
    if (r == 0) return 1;   // Ace
    if (r >= 10) return 10; // J,Q,K
    return r + 1;           // 2..10
}

void shuffleDeck(vector<card>& deck) {
    static random_device rd;
    static mt19937 rng(rd());
    shuffle(deck.begin(), deck.end(), rng);
}

void createDeck(vector<card>& deck) {
    const string suits[] = {"Clubs", "Diamonds", "Hearts", "Spades"};
    const string ranks[] = {"A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};

    deck.clear();
    deck.reserve(52);

    for (const auto& s : suits) {
        for (int r = 0; r < 13; ++r) {
            deck.emplace_back(s, ranks[r], blackjackValueForRankIndex(r));
        }
    }
}

void checkDeck(const vector<card>& deck) {
    for (const auto& c : deck) {
        cout << c.name << " of " << c.suit << " (value " << c.value << ")\n";
    }
}


static int pileCapacityForFirstCard(const card& first) {
    // capacity = 13 - first.value + 1
    if (first.value < 1 || first.value > 13) return 0;
    return 13 - first.value + 1;
}

// Builds piles from the deck in order until the next pile cannot be completely filled.
vector<pile> buildPilesUntilIncomplete(const vector<card>& deck, size_t& cards_used) {
    vector<pile> piles;
    cards_used = 0;

    while (cards_used < deck.size()) {
        //check size of the pile before building
        const card& first = deck[cards_used];
        const int capacity = pileCapacityForFirstCard(first);
        if (capacity <= 0) break;

        //if not enough cards left for pile send back used
        const size_t remaining = deck.size() - cards_used;
        if (remaining < static_cast<size_t>(capacity)) break;

        //create the pile, populate, and add to set of piles
        pile p;
        for (int i = 0; i < capacity; ++i) {
            p.add(deck[cards_used++]);
        }
        piles.push_back(std::move(p));
    }

    return piles;
}
void discardPiles(vector<pile>& piles, const int (&pilesToKeep)[3], int& numLeftover){
    
    //for each item in the pile, check if the index is in piles to keep
    for (size_t i = 0; i < piles.size(); ++i) {
        const bool keep =
            (static_cast<int>(i) == pilesToKeep[0]-1) ||
            (static_cast<int>(i) == pilesToKeep[1]-1) ||
            (static_cast<int>(i) == pilesToKeep[2]-1);

        if (!keep) {
            numLeftover += piles[i].size(); // count THIS pile once
            piles[i].clear();               // delete THIS pile
        }
    }

}

int main() {
    vector<card> deck;
    int numLeftover;
    createDeck(deck);
    shuffleDeck(deck);

    int pilesToKeep[3];
    int finalPileIndex;
    int magicNumber;

    // debug check shuffled
    //checkDeck(deck);

    size_t used = 0;
    //generate set of piles
    vector<pile> piles = buildPilesUntilIncomplete(deck, used);
    //get num of cards not used
    numLeftover = deck.size() - used;

    cout << "The piles are: \n";

    //show the piles, just pile number and size
    for (size_t i = 0; i < piles.size(); ++i) {
        cout << "=== Pile " << (i + 1) <<  " ===\n";
    }

    cout << "Leftover: " << numLeftover << endl; 
    cout << "Pick the first pile to keep (just the number): ";
    cin >> pilesToKeep[0];
    cout << "Pick the second pile to keep (just the number): ";
    cin >> pilesToKeep[1];
    cout << "Pick the third pile to keep (just the number): ";
    cin >> pilesToKeep[2];

    //discard any pile thats not in the pilesToKeep[]
    discardPiles(piles, pilesToKeep, numLeftover);

    //list the remaining piles numbers
    cout << "=== Remaining Piles ===\n";
    for (size_t i = 0; i < piles.size(); ++i) {
        if(!piles[i].empty()) 
            cout << "=== Pile " << (i + 1) <<  " ===\n";
    }
    cout << "Select the last pile to keep (number only): ";
    cin >> finalPileIndex;

    finalPileIndex --;

    bool secondLoop = false;

    cout << "The cards revealed ";
    //add the top two values from the two remaining piles + 10
    for(int i = 0; i < piles.size(); i ++){
        int tcv = piles.at(i).topCardValue();
        if(i != finalPileIndex){
            //if not empty then add number for magic number
            if(tcv != 0){
                cout << tcv;
                magicNumber += tcv;
                if(secondLoop){
                    cout << "\n";
                    break;
                }
                cout << " and ";

            }
        }
    }
    magicNumber += 10;
    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // flush leftover input
    cout << "The Magic Number is: " << magicNumber<< "\nPress Enter to Continue...";
    cin.get();
    //get remainder of cards from the discard pile after subracting magic number
    cout << "There are " << numLeftover << " left\nThe remainder of the cards shows the value at the top of the pile: " << numLeftover << "-" << magicNumber << " = " << (numLeftover - magicNumber) << "\nPress Enter to Continue...";
    cin.get();
    cout << "The final pile contains: \n";
    for (const card& c : piles[finalPileIndex].cards) {
        cout << c.name << " of " << c.suit << " (value " << c.value << ")\n";
    }

    return 0;
}
