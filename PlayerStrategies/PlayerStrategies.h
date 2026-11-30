#ifndef PLAYERSTRATEGIES_H
#define PLAYERSTRATEGIES_H

#include <iostream>
#include <string>
#include <vector>

using namespace std;

class Player;
class Territory;
class Deck;

// Abstract strategy that decides how a Player issues orders, attacks and defends.
class PlayerStrategy {
public:
    PlayerStrategy();
    PlayerStrategy(Player* player);
    PlayerStrategy(const PlayerStrategy& other);
    PlayerStrategy& operator=(const PlayerStrategy& other);
    virtual ~PlayerStrategy();

    // Issues at most one order; returns false when the player is done this phase.
    virtual bool issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder) = 0;
    // Territories the player wants to attack.
    virtual vector<Territory*> toAttack() = 0;
    // Territories the player wants to defend.
    virtual vector<Territory*> toDefend() = 0;
    // Name of the strategy, e.g. "Aggressive".
    virtual string getStrategyName() const = 0;

    void setPlayer(Player* player);
    Player* getPlayer() const;

    friend ostream& operator<<(ostream& out, const PlayerStrategy& strategy);

protected:
    // Player using this strategy (not owned).
    Player* p;
};

// Asks the user for every decision.
class HumanPlayerStrategy : public PlayerStrategy {
public:
    HumanPlayerStrategy();
    HumanPlayerStrategy(Player* player);
    HumanPlayerStrategy(const HumanPlayerStrategy& other);
    HumanPlayerStrategy& operator=(const HumanPlayerStrategy& other);
    ~HumanPlayerStrategy();

    bool issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder);
    vector<Territory*> toAttack();
    vector<Territory*> toDefend();
    string getStrategyName() const;
};

// Deploys on its strongest territory and keeps attacking enemies.
class AggressivePlayerStrategy : public PlayerStrategy {
public:
    AggressivePlayerStrategy();
    AggressivePlayerStrategy(Player* player);
    AggressivePlayerStrategy(const AggressivePlayerStrategy& other);
    AggressivePlayerStrategy& operator=(const AggressivePlayerStrategy& other);
    ~AggressivePlayerStrategy();

    bool issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder);
    vector<Territory*> toAttack();
    vector<Territory*> toDefend();
    string getStrategyName() const;
};

// Reinforces its weakest territories and never attacks.
class BenevolentPlayerStrategy : public PlayerStrategy {
public:
    BenevolentPlayerStrategy();
    BenevolentPlayerStrategy(Player* player);
    BenevolentPlayerStrategy(const BenevolentPlayerStrategy& other);
    BenevolentPlayerStrategy& operator=(const BenevolentPlayerStrategy& other);
    ~BenevolentPlayerStrategy();

    bool issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder);
    vector<Territory*> toAttack();
    vector<Territory*> toDefend();
    string getStrategyName() const;
};

// Never issues orders; becomes Aggressive once attacked.
class NeutralPlayerStrategy : public PlayerStrategy {
public:
    NeutralPlayerStrategy();
    NeutralPlayerStrategy(Player* player);
    NeutralPlayerStrategy(const NeutralPlayerStrategy& other);
    NeutralPlayerStrategy& operator=(const NeutralPlayerStrategy& other);
    ~NeutralPlayerStrategy();

    bool issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder);
    vector<Territory*> toAttack();
    vector<Territory*> toDefend();
    string getStrategyName() const;
};

// Conquers every adjacent enemy territory once per turn.
class CheaterPlayerStrategy : public PlayerStrategy {
public:
    CheaterPlayerStrategy();
    CheaterPlayerStrategy(Player* player);
    CheaterPlayerStrategy(const CheaterPlayerStrategy& other);
    CheaterPlayerStrategy& operator=(const CheaterPlayerStrategy& other);
    ~CheaterPlayerStrategy();

    bool issueOrder(Deck* deck, int& armiesToDeploy, int& nextOrder);
    vector<Territory*> toAttack();
    vector<Territory*> toDefend();
    string getStrategyName() const;
};

#endif
