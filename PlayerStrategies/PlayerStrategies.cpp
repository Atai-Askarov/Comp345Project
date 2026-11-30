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

NeutralPlayerStrategy::NeutralPlayerStrategy() : PlayerStrategy() {}

NeutralPlayerStrategy::NeutralPlayerStrategy(Player* player) : PlayerStrategy(player) {}

NeutralPlayerStrategy::NeutralPlayerStrategy(const NeutralPlayerStrategy& other) : PlayerStrategy(other) {}

NeutralPlayerStrategy& NeutralPlayerStrategy::operator=(const NeutralPlayerStrategy& other) {
    PlayerStrategy::operator=(other);
    return *this;
}

NeutralPlayerStrategy::~NeutralPlayerStrategy() {}

// Never issues an order.
bool NeutralPlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) {
    return false;
}

// Never attacks.
vector<Territory*> NeutralPlayerStrategy::toAttack() {
    vector<Territory*> result;
    return result;
}

// Owned territories.
vector<Territory*> NeutralPlayerStrategy::toDefend() {
    vector<Territory*> result;
    return result;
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

// Takes over every adjacent enemy territory once per turn.
bool CheaterPlayerStrategy::issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) {
    return false;
}

// All enemy territories adjacent to owned territories.
vector<Territory*> CheaterPlayerStrategy::toAttack() {
    vector<Territory*> result;
    return result;
}

// Owned territories.
vector<Territory*> CheaterPlayerStrategy::toDefend() {
    vector<Territory*> result;
    return result;
}

string CheaterPlayerStrategy::getStrategyName() const { return "Cheater"; }
