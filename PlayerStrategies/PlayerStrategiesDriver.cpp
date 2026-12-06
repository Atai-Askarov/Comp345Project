#include "PlayerStrategies.h"
#include "../Player/Player.h"
#include "../Map/Map.h"
#include "../Orders/Orders.h"
#include "../Cards/Cards.h"

#include <initializer_list>
#include <iostream>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {

void heading(const char* title) {
    cout << "\n----------------------------------------\n" << title
         << "\n----------------------------------------\n";
}

// Show ownership and army counts before and after orders execute.
void showState(const char* label, initializer_list<const Territory*> territories) {
    cout << label << "\n";
    for (const Territory* territory : territories) {
        const Player* owner = territory->getOwner();
        cout << "  " << territory->getName() << " | "
             << (owner ? owner->getName() : "Unowned") << " | "
             << territory->getArmies() << " armies\n";
    }
}

// Use the same Player entry point for every issuing phase.
void issueTurn(Player& player, Deck* deck = nullptr) {
    cout << player.getName() << " uses " << *player.getStrategy() << ".\n";
    int remaining = player.getReinforcementPool();
    int nextOrder = 0;
    while (player.issueOrder(deck, remaining, nextOrder)) {
        OrdersList& orders = *player.getOrdersList();
        cout << "Order queued: " << orders.getOrder(orders.getOrdersListSize() - 1)->getName() << '\n';
    }
}

// Orders use their own execution-time validation.
void executeTurn(OrdersList& orders) {
    while (orders.getOrdersListSize() > 0) {
        Orders* order = orders.getOrder(0);
        order->execute();
        orders.remove(0);
    }
    Orders::endTurn();
}

// Let the presenter pick a territory and an order from the Human menu.
void demonstrateHuman() {
    heading("Human - Choose your orders");
    Territory home(1, "Harbor", nullptr), ridge(2, "Ridge", nullptr);
    Player human("Alex"), opponent("Opponent");
    OrdersList orders;
    Hand hand;
    Deck deck;
    hand.addCard(new Card(CardType::Bomb));
    human.setHand(&hand);
    human.setOrdersList(&orders);
    human.setStrategy(new HumanPlayerStrategy());
    human.addTerritory(&home);
    opponent.addTerritory(&ridge);
    home.addNeighbour(&ridge);
    human.addReinforcements(3);

    cout << "Use the numbered prompts to deploy to Harbor, advance to Ridge, or play your card.\n";
    issueTurn(human, &deck);
    if (orders.getOrdersListSize() == 0) cout << "The Human queued no orders.\n";
    executeTurn(orders);
    showState("Result", {&home, &ridge});
}

// Show a defensive move even with an enemy within reach of the donor.
void demonstrateBenevolent() {
    heading("Benevolent - Reinforce the weakest territory");
    Territory village(1, "Village", nullptr), fort(2, "Fort", nullptr);
    Territory border(3, "Enemy Border", nullptr);
    Player benevolent("Blair"), opponent("Opponent");
    OrdersList orders;
    benevolent.setOrdersList(&orders);
    benevolent.setStrategy(new BenevolentPlayerStrategy());
    benevolent.addTerritory(&village);
    benevolent.addTerritory(&fort);
    opponent.addTerritory(&border);
    fort.setArmies(10);
    fort.addNeighbour(&village);
    fort.addNeighbour(&border);
    benevolent.addReinforcements(2);

    showState("Starting state (2 reinforcements available)", {&village, &fort, &border});
    cout << "Decision: deploy to Village and move armies there from Fort.\n";
    issueTurn(benevolent);
    executeTurn(orders);
    if (village.getArmies() != 6 || fort.getArmies() != 6 || border.getOwner() != &opponent) {
        throw logic_error("Benevolent did not reinforce Village as expected.");
    }
    showState("Result - Enemy Border stayed with Opponent", {&village, &fort, &border});
}

// One attacker cannot defeat a three-army garrison in a single volley.
void demonstrateAggressive(bool startNeutral) {
    heading(startNeutral ? "Neutral - No orders until attacked" : "Aggressive - Reinforce and attack");
    Territory stronghold(1, "Stronghold", nullptr), outpost(2, "Outpost", nullptr);
    Territory raidCamp(3, "Raid Camp", nullptr), border(4, "Enemy Border", nullptr);
    Player neutral("Casey"), opponent("Opponent");
    OrdersList orders;
    neutral.setOrdersList(&orders);
    if (startNeutral) neutral.setStrategy(new NeutralPlayerStrategy());
    else neutral.setStrategy(new AggressivePlayerStrategy());
    neutral.addTerritory(&stronghold);
    neutral.addTerritory(&outpost);
    opponent.addTerritory(&raidCamp);
    opponent.addTerritory(&border);
    stronghold.setArmies(3);
    outpost.setArmies(1);
    raidCamp.setArmies(1);
    raidCamp.addNeighbour(&stronghold);
    outpost.addNeighbour(&stronghold);
    stronghold.addNeighbour(&border);
    neutral.addReinforcements(4);
    showState("Starting state (4 reinforcements available)", {&stronghold, &outpost, &raidCamp, &border});
    if (startNeutral) {
        issueTurn(neutral);
        if (orders.getOrdersListSize() != 0) throw logic_error("Neutral queued an order.");
        cout << "Casey queued 0 orders. Opponent sends 1 army from Raid Camp to Stronghold.\n";
        Advance raid(&opponent, &raidCamp, &stronghold, 1);
        raid.execute();
        if (stronghold.getOwner() != &neutral || neutral.getStrategy()->getStrategyName() != "Aggressive") {
            throw logic_error("Casey did not switch to Aggressive after the attack.");
        }
        heading("STRATEGY CHANGED: Neutral -> Aggressive");
        showState("After the attack", {&stronghold, &outpost, &raidCamp, &border});
        cout << "On Casey's next turn\n";
    }
    cout << "Decision: reinforce Stronghold, then attack Enemy Border.\n";
    issueTurn(neutral);
    executeTurn(orders);
    if (neutral.getReinforcementPool() != 0 || outpost.getArmies() != 0 || border.getOwner() != &neutral) {
        throw logic_error("Aggressive did not reinforce and attack as expected.");
    }
    showState("Result - Casey captured Enemy Border", {&stronghold, &outpost, &raidCamp, &border});
}

// Shared neighbors are captured once and the next layer waits one turn.
void demonstrateCheater() {
    heading("Cheater - Automatic adjacent captures");
    Territory west(1, "West", nullptr), east(2, "East", nullptr);
    Territory bridge(3, "Bridge", nullptr), port(4, "Port", nullptr);
    Territory inland(5, "Inland", nullptr);
    Player cheater("Drew"), opponent("Opponent");
    OrdersList orders;
    cheater.setOrdersList(&orders);
    cheater.setStrategy(new CheaterPlayerStrategy());
    cheater.addTerritory(&west);
    cheater.addTerritory(&east);
    opponent.addTerritory(&bridge);
    opponent.addTerritory(&port);
    opponent.addTerritory(&inland);
    west.addNeighbour(&bridge);
    east.addNeighbour(&bridge);
    east.addNeighbour(&port);
    bridge.addNeighbour(&inland);

    cout << "West and East both border Bridge. East also borders Port.\n";
    showState("Starting state", {&west, &east, &bridge, &port, &inland});
    cout << "Decision: take Bridge and Port this turn.\n";
    issueTurn(cheater);
    if (bridge.getOwner() != &cheater || port.getOwner() != &cheater ||
        inland.getOwner() != &opponent || cheater.getTerritories().size() != 4 ||
        orders.getOrdersListSize() != 0) {
        throw logic_error("Cheater did not capture exactly the first layer.");
    }
    cout << "Drew captured Bridge and Port without queuing orders. Inland still belongs to Opponent.\n";
    showState("Result after turn 1", {&bridge, &port, &inland});
    cout << "Next turn: Drew owns Bridge, which borders Inland.\n";
    issueTurn(cheater);
    if (inland.getOwner() != &cheater) throw logic_error("Cheater did not capture Inland.");
    showState("Result after turn 2 - Drew captured Inland", {&inland});
}

} // namespace

// Demonstrate distinct strategies and an in-game replacement.
void testPlayerStrategies() {
    for (;;) {
        heading("COMP 345 Assignment 3 Part 1 - Player Strategies");
        cout << "  1. Human\n  2. Aggressive\n  3. Benevolent\n"
             << "  4. Neutral and its switch to Aggressive\n  5. Cheater\n"
             << "  6. Run all demonstrations\n  0. Exit\n";
        cout << "Demonstration number: ";
        string line, extra;
        if (!getline(cin, line)) return;
        istringstream input(line);
        int choice;
        if (!(input >> choice) || input >> extra || choice < 0 || choice > 6) {
            cout << "Enter one menu number from 0 to 6.\n";
            continue;
        }
        if (choice == 0) return;
        if (choice == 1 || choice == 6) demonstrateHuman();
        if (choice == 2 || choice == 6) demonstrateAggressive(false);
        if (choice == 3 || choice == 6) demonstrateBenevolent();
        if (choice == 4 || choice == 6) demonstrateAggressive(true);
        if (choice == 5 || choice == 6) demonstrateCheater();
    }
}

int main() {
    try {
        testPlayerStrategies();
        return 0;
    } catch (const exception& error) {
        cerr << "Demonstration failed: " << error.what() << '\n';
        return 1;
    }
}
