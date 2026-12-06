#ifndef COMMANDPROCESSING_H
#define COMMANDPROCESSING_H
#include "../Logger/LoggingObserver.h"

#include <fstream>
#include <iostream>
#include <list>
#include <string>
#include <vector>

class GameEngine;

/**
 * The settings of a tournament, as given by the command
 * "tournament -M <maps> -P <strategies> -G <games> -D <max turns>".
 * The command processor only creates one from a command that passed validation,
 * so the game engine can rely on 1 to 5 different maps, 2 to 4 different computer
 * strategies (lower case), 1 to 5 games per map and 10 to 50 turns per game.
 */
class TournamentParameters {
public:
    /** Creates empty parameters: no maps, no strategies, 0 games and 0 turns. */
    TournamentParameters();

    /** Creates parameters from values that were already checked. */
    TournamentParameters(const std::vector<std::string>& maps,
                         const std::vector<std::string>& strategies,
                         int games, int maxTurns);

    /** Copy constructor. Deep-copies the lists. */
    TournamentParameters(const TournamentParameters& other);

    /** Assignment operator. Deep-copies the lists. */
    TournamentParameters& operator=(const TournamentParameters& other);

    /** Destructor. Deletes the lists. */
    ~TournamentParameters();

    /** Returns the map files to play, in the order they were given. */
    const std::vector<std::string>& getMaps() const;

    /** Returns the player strategies (aggressive, benevolent, neutral, cheater), in lower case. */
    const std::vector<std::string>& getStrategies() const;

    /** Returns the number of games to play on each map. */
    int getGames() const;

    /** Returns the number of turns after which a game is declared a draw. */
    int getMaxTurns() const;

    /** Stream insertion: prints the parameters the way the tournament report starts. */
    friend std::ostream& operator<<(std::ostream& out, const TournamentParameters& parameters);

private:
    std::vector<std::string>* maps;       // Map files to play (owned)
    std::vector<std::string>* strategies; // Strategy names in lower case (owned)
    int games;                            // Games per map
    int maxTurns;                         // Turns after which a game is a draw
};

/**
 * A Command is one line typed by the user (or read from a file), for example
 * "loadmap europe.map". It stores the original text and, once the command has
 * been handled, a string describing its effect (or the reason it was rejected).
 * A tournament command that passed validation also carries its parsed parameters.
 */
class Command : public Subject, public ILoggable {
public:
    /** Creates a command from the text that was read; its effect starts empty. */
    explicit Command(const std::string& text);

    /** Copy constructor. */
    Command(const Command& other);

    /** Assignment operator. */
    Command& operator=(const Command& other);

    /** Destructor. */
    ~Command();

    /** Returns the full text of the command exactly as it was read. */
    std::string getText() const;

    /** Returns the command word (first word of the text) in lower case. */
    std::string getName() const;

    /** Returns everything after the command word (map file or player name), trimmed. */
    std::string getArgument() const;

    /** Returns the saved effect, or an empty string if none was saved yet. */
    std::string getEffect() const;

    /** Records the effect of this command (or the error that rejected it). */
    void saveEffect(const std::string& effectText);

    /**
     * Returns the parsed parameters of a validated tournament command, or nullptr
     * for any other command (or a tournament command that was not validated).
     * The parameters are owned by this command.
     */
    const TournamentParameters* getTournamentParameters() const;

    /** Stores a copy of the parsed tournament parameters in this command. */
    void setTournamentParameters(const TournamentParameters& parameters);

    /** Returns the log line for this command's effect. */
    std::string stringToLog() const override;

    /** Stream insertion: prints the command text and its effect. */
    friend std::ostream& operator<<(std::ostream& out, const Command& command);

private:
    std::string text;                 // Text of the command as it was read
    std::string effect;               // Effect of the command, or the error message if it was rejected
    TournamentParameters* tournament; // Parsed tournament settings, or nullptr (owned)
};

/**
 * Collects the winner of every game of a tournament and builds the report that
 * is written to the log file. Games are recorded in play order: every game of
 * the first map, then every game of the second map, and so on. The game engine
 * writes the report to the log by calling notify(&results) once all games are done.
 */
class TournamentResults : public ILoggable {
public:
    /** Creates an empty report for a tournament with the given parameters (they are copied). */
    explicit TournamentResults(const TournamentParameters& parameters);

    /** Copy constructor. Deep-copies the parameters and the recorded results. */
    TournamentResults(const TournamentResults& other);

    /** Assignment operator. Deep-copies the parameters and the recorded results. */
    TournamentResults& operator=(const TournamentResults& other);

    /** Destructor. Deletes the parameters and the recorded results. */
    ~TournamentResults();

    /**
     * Records the outcome of the next game: the name of the winning strategy, or
     * "draw" (or an empty text) when nobody won. Returns false, and records nothing,
     * if every game of the tournament already has a result.
     */
    bool recordResult(const std::string& winner);

    /** Returns how many game results were recorded so far. */
    int getRecordedCount() const;

    /** Returns how many games the tournament has in total (maps times games per map). */
    int getTotalGames() const;

    /** Returns the report: the tournament parameters followed by the table of results. */
    std::string stringToLog() const override;

    /** Stream insertion: prints the same report. */
    friend std::ostream& operator<<(std::ostream& out, const TournamentResults& results);

private:
    TournamentParameters* parameters;   // Settings of the tournament (owned)
    std::vector<std::string>* winners;  // Display name of each result, in play order (owned)
};

/**
 * A CommandProcessor gets commands from the console, stores them in a list of
 * Command objects and checks whether they are valid in the current game state.
 * Game components must obtain their commands through getCommand().
 */
class CommandProcessor : public Subject, public ILoggable {
public:
    /** Creates a processor that validates commands against the state of 'engine' (not owned). */
    explicit CommandProcessor(GameEngine* engine);

    /** Copy constructor. Deep-copies the saved commands; the engine is shared. */
    CommandProcessor(const CommandProcessor& other);

    /** Assignment operator. Deep-copies the saved commands; the engine is shared. */
    CommandProcessor& operator=(const CommandProcessor& other);

    /** Virtual destructor. Deletes every saved command. */
    virtual ~CommandProcessor();

    /**
     * Reads the next command, saves it in the list and returns it.
     * Returns nullptr when there is no more input. The returned Command is owned
     * by this processor.
     */
    Command* getCommand();

    /**
     * Checks that 'command' is valid in the current game state. If it is not, an
     * error message is saved in the command's effect. Returns true when valid.
     * A tournament command is also parsed: its options must be correct and it is
     * only valid in the start state. When it is valid, its parameters are stored
     * in the command (see Command::getTournamentParameters()).
     */
    bool validate(Command* command);

    /** Returns all the commands saved so far, oldest first. */
    const std::list<Command*>& getCommands() const;

    /** Stream insertion: prints every saved command with its effect. */
    friend std::ostream& operator<<(std::ostream& out, const CommandProcessor& processor);

    /** Returns the log line for the most recently saved command. */
    std::string stringToLog() const override;

protected:
    /**
     * Reads one non-empty line from the console into 'commandText'.
     * Returns false when the input has ended.
     */
    virtual bool readCommand(std::string& commandText);

    /** Creates a Command from 'commandText', stores it in the list and returns it. */
    Command* saveCommand(const std::string& commandText);

    /** Writes the description used by operator<<; subclasses extend it. */
    virtual void print(std::ostream& out) const;

private:
    GameEngine* engine;            // Game whose current state decides validity (not owned)
    std::list<Command*> commands;  // Commands read so far (owned)

    /** Deletes every saved command. */
    void clearCommands();

    /** Deep-copies the commands of 'other' into this (empty) processor. */
    void copyCommands(const CommandProcessor& other);
};

/**
 * A FileLineReader reads a text file one non-empty line at a time.
 * It is the "adaptee" of the FileCommandProcessorAdapter.
 */
class FileLineReader {
public:
    /** Opens 'fileName' for reading. Use isOpen() to find out whether it worked. */
    explicit FileLineReader(const std::string& fileName);

    /** Copy constructor. Reopens the file and skips the lines already read. */
    FileLineReader(const FileLineReader& other);

    /** Assignment operator. Reopens the file and skips the lines already read. */
    FileLineReader& operator=(const FileLineReader& other);

    /** Destructor. Closes the file. */
    ~FileLineReader();

    /** Returns true if the file was opened successfully. */
    bool isOpen() const;

    /** Reads the next non-empty line into 'line'. Returns false at the end of the file. */
    bool readLineFromFile(std::string& line);

    /** Stream insertion: prints the file name and the number of lines read. */
    friend std::ostream& operator<<(std::ostream& out, const FileLineReader& reader);

private:
    std::string fileName;  // Name of the file being read
    std::ifstream file;    // Open stream on the file
    int linesRead;         // Number of non-empty lines returned so far

    /** Opens the file and skips 'linesToSkip' non-empty lines. */
    void openAndSkip(int linesToSkip);
};

/**
 * Adapter that lets the game read its commands from a saved text file instead of
 * the console. It reuses everything in CommandProcessor and only replaces
 * readCommand() so that the text comes from a FileLineReader.
 */
class FileCommandProcessorAdapter : public CommandProcessor {
public:
    /** Creates an adapter that reads commands from 'fileName'. */
    FileCommandProcessorAdapter(GameEngine* engine, const std::string& fileName);

    /** Copy constructor. Deep-copies the file reader. */
    FileCommandProcessorAdapter(const FileCommandProcessorAdapter& other);

    /** Assignment operator. Deep-copies the file reader. */
    FileCommandProcessorAdapter& operator=(const FileCommandProcessorAdapter& other);

    /** Destructor. Deletes the file reader. */
    ~FileCommandProcessorAdapter() override;

    /** Returns true if the command file was opened successfully. */
    bool isReady() const;

protected:
    /** Reads the next non-empty line of the file into 'commandText'. */
    bool readCommand(std::string& commandText) override;

    /** Extends the base description with the file reader. */
    void print(std::ostream& out) const override;

private:
    FileLineReader* fileReader; // Source of the commands (owned)
};

#endif
