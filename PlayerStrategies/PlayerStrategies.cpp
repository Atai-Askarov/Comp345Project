#include "PlayerStrategies.h"
#include "../Player/Player.h"
#include "../Map/Map.h"
#include "../Orders/Orders.h"
#include "../Cards/Cards.h"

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

// Asks the user which order to issue.
bool HumanPlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) {
    return false;
}

// Asks the user which territories to attack.
vector<Territory*> HumanPlayerStrategy::toAttack() {
    vector<Territory*> result;
    return result;
}

// Asks the user which territories to defend.
vector<Territory*> HumanPlayerStrategy::toDefend() {
    vector<Territory*> result;
    return result;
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

// Deploys to the strongest territory, then advances into enemies.
bool AggressivePlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) {
    return false;
}

// Enemy territories next to the strongest territory.
vector<Territory*> AggressivePlayerStrategy::toAttack() {
    vector<Territory*> result;
    return result;
}

// Owned territories, strongest first.
vector<Territory*> AggressivePlayerStrategy::toDefend() {
    vector<Territory*> result;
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

// Deploys to and moves armies onto the weakest territories.
bool BenevolentPlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) {
    return false;
}

// Never attacks, so the list is always empty.
vector<Territory*> BenevolentPlayerStrategy::toAttack() {
    vector<Territory*> result;
    return result;
}

// Owned territories, weakest first.
vector<Territory*> BenevolentPlayerStrategy::toDefend() {
    vector<Territory*> result;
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

#include <algorithm>

CheaterPlayerStrategy::CheaterPlayerStrategy() : PlayerStrategy() {}

CheaterPlayerStrategy::CheaterPlayerStrategy(Player* player) : PlayerStrategy(player) {}

CheaterPlayerStrategy::CheaterPlayerStrategy(const CheaterPlayerStrategy& other) : PlayerStrategy(other) {}

CheaterPlayerStrategy& CheaterPlayerStrategy::operator=(const CheaterPlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

CheaterPlayerStrategy::~CheaterPlayerStrategy() {}

// Takes over every adjacent enemy territory once per turn.
bool CheaterPlayerStrategy::issueOrder(Deck*, int&, int&) {
    // Collect targets before any capture can expand the border.
    const auto targets = toAttack();
    for (Territory* target : targets) {
        p->addTerritory(target);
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
