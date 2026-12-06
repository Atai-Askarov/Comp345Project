#include "PlayerStrategies.h"
#include "../Player/Player.h"
#include "../Map/Map.h"
#include "../Orders/Orders.h"
#include "../Cards/Cards.h"
#include <algorithm>
#include <sstream>

static vector<Territory*> ownedTerritories(const Player* player);

// Collect each adjacent territory outside the player's holdings once.
static vector<Territory*> attackTargets(const vector<Territory*>& sources, const Player* player) {
    vector<Territory*> targets;
    for (Territory* source : sources) {
        for (Territory* target : source->getNeighbours()) {
            if (target && target->getOwner() != player &&
                find(targets.begin(), targets.end(), target) == targets.end()) {
                targets.push_back(target);
            }
        }
    }
    return targets;
}

// A successful play removes its card from the hand.
static bool playComputerCard(Player* player, Deck* deck, bool defensiveOnly) {
    Hand* hand = player->getHand();
    OrdersList* orders = player->getOrdersList();
    if (!deck || !hand || !orders) return false;
    for (Card* card : *hand->getCards()) {
        if (defensiveOnly && card->getType() != CardType::Diplomacy) continue;
        if (card->play(*hand, *deck, *orders, *player)) return true;
    }
    return false;
}

// ---------------- PlayerStrategy ----------------

PlayerStrategy::PlayerStrategy() : p(nullptr) {}

PlayerStrategy::PlayerStrategy(Player* player) : p(player) {}

// The player is shared, not copied.
PlayerStrategy::PlayerStrategy(const PlayerStrategy& other) : p(other.p) {}

PlayerStrategy& PlayerStrategy::operator=(const PlayerStrategy& other) {
    if (this != &other) {
        p = other.p;
    }
    return *this;
}

// The player is not owned, so nothing is deleted.
PlayerStrategy::~PlayerStrategy() {}

void PlayerStrategy::setPlayer(Player* player) { p = player; }

Player* PlayerStrategy::getPlayer() const { return p; }

// Prints the strategy name, which works for every subclass.
ostream& operator<<(ostream& out, const PlayerStrategy& strategy) {
    out << strategy.getStrategyName() << " strategy";
    return out;
}

// ---------------- HumanPlayerStrategy ----------------

HumanPlayerStrategy::HumanPlayerStrategy() : PlayerStrategy() {}

HumanPlayerStrategy::HumanPlayerStrategy(Player* player) : PlayerStrategy(player) {}

HumanPlayerStrategy::HumanPlayerStrategy(const HumanPlayerStrategy& other) : PlayerStrategy(other) {}

HumanPlayerStrategy& HumanPlayerStrategy::operator=(const HumanPlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

HumanPlayerStrategy::~HumanPlayerStrategy() {}

PlayerStrategy* HumanPlayerStrategy::clone() const {
    return new HumanPlayerStrategy(*this);
}

// Read one number per prompt. Zero lets the user cancel a selection.
static bool readChoice(const char* prompt, size_t maximum, int& choice) {
    for (string line; cout << prompt && getline(cin, line);) {
        istringstream input(line);
        string extra;
        if (input >> choice && !(input >> extra) && choice >= 0 &&
            static_cast<size_t>(choice) <= maximum) return true;
        cout << "Enter a whole number from 0 to " << maximum << ".\n";
    }
    return false;
}

// Ask for one action at a time and use the existing order validation.
bool HumanPlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) {
    const auto owned = toDefend();
    OrdersList* orders = p ? p->getOrdersList() : nullptr;
    if (owned.empty() || !orders) return false;
    auto targets = owned;
    const auto enemies = toAttack();
    targets.insert(targets.end(), enemies.begin(), enemies.end());
    Hand* hand = p->getHand();
    const size_t cardCount = hand ? hand->getCards()->size() : 0;

    cout << "\nTerritories\n";
    for (size_t i = 0; i < targets.size(); ++i) {
        const bool friendly = i < owned.size();
        cout << "  " << i + 1 << ". " << targets[i]->getName()
             << (friendly ? " - yours, " : " - outside your control, ")
             << (friendly ? p->availableArmies(targets[i]) : targets[i]->getArmies())
             << (friendly ? " armies available\n" : " armies stationed\n");
    }
    cout << "Reinforcements remaining: " << armiesToDeploy << '\n';
    cout << "Cards" << (cardCount == 0 ? ": none\n" : "\n");
    for (size_t i = 0; i < cardCount; ++i) {
        cout << "  " << i + 1 << ". " << *hand->getCards()->at(i) << '\n';
    }

    const bool canDeploy = nextOrder == 0 && armiesToDeploy > 0;
    for (;;) {
        cout << "\nActions\n"
             << "  1. Deploy reinforcements" << (canDeploy ? "" : " (unavailable)") << '\n'
             << "  2. Advance armies\n"
             << "  3. Play a card" << (deck && cardCount ? "" : " (unavailable)") << '\n'
             << "  0. Finish issuing orders\n";
        int action;
        if (!readChoice("Action number: ", 3, action) || action == 0) return false;

        int target, amount;
        if (action == 1) {
            if (!canDeploy) {
                cout << "Deploy requires reinforcements and must come before advances or cards.\n";
                continue;
            }
            if (!readChoice("Your territory number (0 to cancel): ", owned.size(), target)) return false;
            if (target == 0) continue;
            if (!readChoice("Armies to deploy (0 to cancel): ", armiesToDeploy, amount)) return false;
            if (amount == 0) continue;
            if (p->queueDeploy(owned[target - 1], amount, armiesToDeploy)) return true;
            cout << "Deploy could not be queued on that territory. Choose another amount or territory.\n";
        } else if (action == 2) {
            int source;
            if (!readChoice("Source territory number (0 to cancel): ", owned.size(), source)) return false;
            if (source == 0) continue;
            Territory* from = owned[source - 1];
            const int available = p->availableArmies(from);
            if (available <= 0) {
                cout << from->getName() << " has no armies available to move.\n";
                continue;
            }
            if (!readChoice("Destination territory number (0 to cancel): ", targets.size(), target)) return false;
            if (target == 0) continue;
            if (!readChoice("Armies to advance (0 to cancel): ", available, amount)) return false;
            if (amount == 0) continue;
            if (p->queueAdvance(from, targets[target - 1], amount)) {
                nextOrder = 1;
                return true;
            }
            cout << "Advance could not be queued. Choose a valid adjacent destination.\n";
        } else {
            if (!deck || cardCount == 0) {
                cout << "There are no cards available to play.\n";
                continue;
            }
            if (!readChoice("Card number (0 to cancel): ", cardCount, target)) return false;
            if (target == 0) continue;
            if (hand->getCards()->at(target - 1)->play(*hand, *deck, *orders, *p)) {
                nextOrder = 1;
                return true;
            }
            cout << "That card cannot be played right now. It remains in your hand.\n";
        }
    }
}

// The order prompt lets the user choose from these targets.
vector<Territory*> HumanPlayerStrategy::toAttack() {
    return attackTargets(toDefend(), p);
}

// The order prompt lets the user choose from these territories.
vector<Territory*> HumanPlayerStrategy::toDefend() {
    return ownedTerritories(p);
}

string HumanPlayerStrategy::getStrategyName() const { return "Human"; }

// ---------------- AggressivePlayerStrategy ----------------

AggressivePlayerStrategy::AggressivePlayerStrategy() : PlayerStrategy() {}

AggressivePlayerStrategy::AggressivePlayerStrategy(Player* player) : PlayerStrategy(player) {}

AggressivePlayerStrategy::AggressivePlayerStrategy(const AggressivePlayerStrategy& other) : PlayerStrategy(other) {}

AggressivePlayerStrategy& AggressivePlayerStrategy::operator=(const AggressivePlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

AggressivePlayerStrategy::~AggressivePlayerStrategy() {}

PlayerStrategy* AggressivePlayerStrategy::clone() const {
    return new AggressivePlayerStrategy(*this);
}

// Deploys to the strongest territory, then advances into enemies.
bool AggressivePlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int&) {
    const auto owned = toDefend();
    if (owned.empty() || !p->getOrdersList()) return false;
    Territory* strongest = owned.front();
    if (armiesToDeploy > 0 && p->queueDeploy(strongest, armiesToDeploy, armiesToDeploy)) return true;

    // Bring adjacent friendly armies to the strongest territory first.
    for (Territory* source : owned) {
        if (source != strongest &&
            p->queueAdvance(source, strongest, p->availableArmies(source))) return true;
    }
    // Spend each source's remaining armies on its first valid attack.
    for (Territory* source : owned) {
        for (Territory* target : source->getNeighbours()) {
            if (target && target->getOwner() != p &&
                p->queueAdvance(source, target, p->availableArmies(source))) return true;
        }
    }
    return playComputerCard(p, deck, false);
}

// Start with neighbors of the strongest territory.
vector<Territory*> AggressivePlayerStrategy::toAttack() {
    return attackTargets(toDefend(), p);
}

// Owned territories, strongest first.
vector<Territory*> AggressivePlayerStrategy::toDefend() {
    auto result = ownedTerritories(p);
    stable_sort(result.begin(), result.end(), [](Territory* a, Territory* b) {
        return a->getArmies() > b->getArmies();
    });
    return result;
}

string AggressivePlayerStrategy::getStrategyName() const { return "Aggressive"; }

// ---------------- BenevolentPlayerStrategy ----------------

BenevolentPlayerStrategy::BenevolentPlayerStrategy() : PlayerStrategy() {}

BenevolentPlayerStrategy::BenevolentPlayerStrategy(Player* player) : PlayerStrategy(player) {}

BenevolentPlayerStrategy::BenevolentPlayerStrategy(const BenevolentPlayerStrategy& other) : PlayerStrategy(other) {}

BenevolentPlayerStrategy& BenevolentPlayerStrategy::operator=(const BenevolentPlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

BenevolentPlayerStrategy::~BenevolentPlayerStrategy() {}

PlayerStrategy* BenevolentPlayerStrategy::clone() const {
    return new BenevolentPlayerStrategy(*this);
}

// Deploys to and moves armies onto the weakest territories.
bool BenevolentPlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int&) {
    const auto owned = toDefend();
    if (owned.empty() || !p->getOrdersList()) return false;
    if (armiesToDeploy > 0 && p->queueDeploy(owned.front(), armiesToDeploy, armiesToDeploy)) return true;

    for (Territory* target : owned) {
        for (auto source = owned.rbegin(); source != owned.rend(); ++source) {
            // Close the gap without making the donor weaker than the target.
            const int amount = (p->availableArmies(*source) - p->availableArmies(target)) / 2;
            if (amount > 0 && p->queueAdvance(*source, target, amount)) return true;
        }
    }
    return playComputerCard(p, deck, true);
}

// Never attacks, so the list is always empty.
vector<Territory*> BenevolentPlayerStrategy::toAttack() {
    vector<Territory*> result;
    return result;
}

// Owned territories, weakest first.
vector<Territory*> BenevolentPlayerStrategy::toDefend() {
    auto result = ownedTerritories(p);
    stable_sort(result.begin(), result.end(), [](Territory* a, Territory* b) {
        return a->getArmies() < b->getArmies();
    });
    return result;
}

string BenevolentPlayerStrategy::getStrategyName() const { return "Benevolent"; }

// ---------------- NeutralPlayerStrategy ----------------

// Check ownership because a copied Player can share territory references.
static vector<Territory*> ownedTerritories(const Player* player) {
    vector<Territory*> result;
    if (!player) return result;
    for (Territory* territory : player->getTerritories()) {
        if (territory && territory->getOwner() == player) {
            result.push_back(territory);
        }
    }
    return result;
}

NeutralPlayerStrategy::NeutralPlayerStrategy() : PlayerStrategy() {}

NeutralPlayerStrategy::NeutralPlayerStrategy(Player* player) : PlayerStrategy(player) {}

NeutralPlayerStrategy::NeutralPlayerStrategy(const NeutralPlayerStrategy& other) : PlayerStrategy(other) {}

NeutralPlayerStrategy& NeutralPlayerStrategy::operator=(const NeutralPlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

NeutralPlayerStrategy::~NeutralPlayerStrategy() {}

PlayerStrategy* NeutralPlayerStrategy::clone() const {
    return new NeutralPlayerStrategy(*this);
}

// Never issues an order.
bool NeutralPlayerStrategy::issueOrder(Deck*, int&, int&) {
    return false;
}

// Never attacks.
vector<Territory*> NeutralPlayerStrategy::toAttack() {
    return {};
}

// Owned territories.
vector<Territory*> NeutralPlayerStrategy::toDefend() {
    return ownedTerritories(p);
}

string NeutralPlayerStrategy::getStrategyName() const { return "Neutral"; }

// ---------------- CheaterPlayerStrategy ----------------

CheaterPlayerStrategy::CheaterPlayerStrategy() : PlayerStrategy() {}

CheaterPlayerStrategy::CheaterPlayerStrategy(Player* player) : PlayerStrategy(player) {}

CheaterPlayerStrategy::CheaterPlayerStrategy(const CheaterPlayerStrategy& other) : PlayerStrategy(other) {}

CheaterPlayerStrategy& CheaterPlayerStrategy::operator=(const CheaterPlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

CheaterPlayerStrategy::~CheaterPlayerStrategy() {}

PlayerStrategy* CheaterPlayerStrategy::clone() const {
    return new CheaterPlayerStrategy(*this);
}

// Takes over every adjacent enemy territory once per turn.
bool CheaterPlayerStrategy::issueOrder(Deck*, int&, int&) {
    // Collect targets before any capture can expand the border.
    const auto targets = toAttack();
    for (Territory* target : targets) {
        Player* previousOwner = target->getOwner();
        p->addTerritory(target);
        if (previousOwner) previousOwner->onAttacked();
    }
    return false;
}

// List each non-owned neighbour once, even if it borders several territories.
vector<Territory*> CheaterPlayerStrategy::toAttack() {
    vector<Territory*> result;
    for (Territory* territory : toDefend()) {
        for (Territory* neighbour : territory->getNeighbours()) {
            if (neighbour && neighbour->getOwner() != p &&
                std::find(result.begin(), result.end(), neighbour) == result.end()) {
                result.push_back(neighbour);
            }
        }
    }
    return result;
}

// Owned territories.
vector<Territory*> CheaterPlayerStrategy::toDefend() {
    return ownedTerritories(p);
}

string CheaterPlayerStrategy::getStrategyName() const { return "Cheater"; }
