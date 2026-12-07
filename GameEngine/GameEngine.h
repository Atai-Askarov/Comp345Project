#ifndef GAMEENGINE_H
#define GAMEENGINE_H

#include <iostream>
#include <string>
#include <vector>

#include "../Logger/LoggingObserver.h"
#include "../CommandProcessing/CommandProcessing.h"
#include "../Map/Map.h"
#include "../Player/Player.h"
#include "../Cards/Cards.h"

class TournamentParameters;
class State;

/**
 * A Transition is a directed edge of the game's state graph.
 * It is labelled with the console command that triggers it and
 * points to the State that is reached when the command is accepted.
 * The target State is not owned by the Transition (it is owned by the GameEngine).
 */
class Transition
{
public:
    /** Creates a transition labelled with 'command' that leads to 'target'. */
    Transition(const std::string &command, State *target);

    /** Copy constructor. The copy points to the same (non-owned) target state. */
    Transition(const Transition &other);

    /** Assignment operator. The target state is shared, not duplicated. */
    Transition &operator=(const Transition &other);

    /** Destructor. Does not delete the target state since it is not owned. */
    ~Transition();

    /** Returns the command that triggers this transition. */
    std::string getCommand() const;

    /** Returns the state reached by this transition. */
    State *getTarget() const;

    /** Redirects this transition to another target state. */
    void setTarget(State *newTarget);

    /** Stream insertion: prints the command and the name of the target state. */
    friend std::ostream &operator<<(std::ostream &out, const Transition &transition);

private:
    std::string command; // Command typed by the user to take this edge
    State *target;       // Destination state (not owned)
};

/**
 * A State represents one phase of the game. It owns the list of
 * outgoing transitions, which defines the commands that are valid in this phase.
 */
class State
{
public:
    /** Creates a state with the given name and no outgoing transitions. */
    explicit State(const std::string &name);

    /**
     * Copy constructor. Transitions are deep copied, but they keep pointing
     * at the original target states (GameEngine re-links them when it is copied).
     */
    State(const State &other);

    /** Assignment operator. Deep copies the outgoing transitions. */
    State &operator=(const State &other);

    /** Destructor. Deletes the outgoing transitions owned by this state. */
    ~State();

    /** Returns the name of the state. */
    std::string getName() const;

    /** Adds an outgoing transition labelled 'command' leading to 'target'. */
    void addTransition(const std::string &command, State *target);

    /** Returns the transition labelled 'command', or nullptr if there is none. */
    Transition *findTransition(const std::string &command) const;

    /** Returns all outgoing transitions of this state. */
    const std::vector<Transition *> &getTransitions() const;

    /** Returns true if the state has no outgoing transition (end of the game). */
    bool isTerminal() const;

    /** Stream insertion: prints the state name and its outgoing transitions. */
    friend std::ostream &operator<<(std::ostream &out, const State &state);

private:
    std::string name;                      // Name of the game phase
    std::vector<Transition *> transitions; // Outgoing edges (owned)

    /** Deletes every owned transition. */
    void clearTransitions();
};

/**
 * The GameEngine controls the flow of the game. It owns the state graph
 * and keeps track of the current state.
 * Commands that match an outgoing transition of the current state move the
 * engine to the next state; any other command is rejected.
 */

// INHERITING FROM SUBJECT AND ILOGGABLE CLASSES FOR GAME LOGGING
class GameEngine : public Subject, public ILoggable
{
public:
    /** Builds the state graph and places the engine in the "start" state. */
    GameEngine();

    // CONSTRUCTOR ACCEPTING COMMANDPROCESSOR
    explicit GameEngine(CommandProcessor *processor);

    /** Copy constructor. Deep copies the whole state graph and the current state. */
    GameEngine(const GameEngine &other);

    /** Assignment operator. Deep copies the whole state graph and the current state. */
    GameEngine &operator=(const GameEngine &other);

    /** Destructor. Deletes every state (and, through them, every transition). */
    ~GameEngine();

    /**
     * Processes a command typed by the user. Surrounding whitespace and letter
     * case are ignored. Returns true and changes state if the command is valid
     * for the current state; otherwise prints an error and returns false.
     */
    bool processCommand(const std::string &command);

    /// TRANSITIONS STATE THAT NOTIFIES LOGOBSERVER
    // IMPLEMENTS STARTUP PHASE AND STRING IF STATE TRANSITIONS
    void transition(State *newState);
    void startupPhase();
    std::string stringToLog() const override;

    /** Returns the current state. */
    const State *getCurrentState() const;

    /** Returns the name of the current state. */
    std::string getCurrentStateName() const;

    /** Returns the commands that are valid in the current state. */
    std::vector<std::string> getValidCommands() const;

    /** Returns true once the game has reached its final state. */
    bool isFinished() const;

    // GETTERS AND SETTERS FOR THE STARTUP COMPONENTS
    Map *getMap() const;
    Deck *getDeck() const;
    std::vector<Player *> *getPlayers() const;
    CommandProcessor *getCommandProcessor() const;
    void setCommandProcessor(CommandProcessor *processor);

    // Part 3 takes explicit startup context; does not change startup ownership
    // or constructors. Players/Map/Deck remain owned by their original owners.
    void reinforcementPhase(const Map &gameMap, const std::vector<Player *> &activePlayers);
    void issueOrdersPhase(const std::vector<Player *> &activePlayers, Deck *gameDeck);
    void executeOrdersPhase(const Map &gameMap, std::vector<Player *> &activePlayers);
    void eliminatePlayers(const Map &gameMap, std::vector<Player *> &activePlayers);
    Player *checkVictory(const Map &gameMap, const std::vector<Player *> &activePlayers);

    // Update mainGameLoop signature to support a turn cap (-1 = unlimited)
    void mainGameLoop(const Map &gameMap, std::vector<Player *> &activePlayers, Deck *gameDeck, int maxTurns = -1);

    /** Stream insertion: prints the current state and the whole state graph. */
    friend std::ostream &operator<<(std::ostream &out, const GameEngine &engine);

private:
    std::vector<State *> states; // Every state of the game (owned)
    State *currentState;         // State the game is currently in (not owned separately)

    // Select an existing phase state through the teammate's transition hook.
    void enterPlayState(const std::string &name);

    // USER-DEFINED DATA MEMBERS ARE POINTERS
    Map *map;
    Deck *deck;
    std::vector<Player *> *players;
    CommandProcessor *commandProcessor;
    bool ownsCommandProcessor;

    /** Creates the states and transitions of the assignment's state diagram. */
    void buildStateGraph();

    /** Creates a state, stores it in the engine and returns it. */
    State *addState(const std::string &name);

    /** Deep copies the graph of 'other' into this (empty) engine. */
    void copyFrom(const GameEngine &other);

    /** Deletes all states and resets the current state. */
    void clear();

    // HELPER METHODS TO HANDLE STARTUP PHASE COMMANDS AND RETURN EFFECTS
    bool handleLoadMap(const std::string &filename, std::string &effectOut);
    bool handleValidateMap(std::string &effectOut);
    bool handleAddPlayer(const std::string &playerName, std::string &effectOut);
    bool handleGameStart(std::string &effectOut);
    bool handleTournament(const TournamentParameters *params, std::string &effectOut);
    PlayerStrategy *createStrategy(const std::string &strategyName, Player *player);
};

// free function driver
void startupPhaseDriver();

// Callable separately; the existing startup driver and main stay unchanged.
void part3Driver();

// Callable separately; the existing startup driver and main stay unchanged.
void tournamentDriver(int argc = 0, char *argv[] = nullptr);

#endif
