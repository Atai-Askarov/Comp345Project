#include "CommandProcessing.h"

#include "../GameEngine/GameEngine.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

namespace {

/** Removes whitespace at both ends of 'text'. */
std::string trim(const std::string& text) {
    size_t first = 0;
    size_t last = text.size();
    while (first < last && std::isspace(static_cast<unsigned char>(text[first]))) {
        ++first;
    }
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1]))) {
        --last;
    }
    return text.substr(first, last - first);
}

/** Returns 'text' converted to lower case. */
std::string toLower(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

/** Returns 'text' in lower case with its first letter in upper case ("cheater" becomes "Cheater"). */
std::string capitalize(const std::string& text) {
    std::string result = toLower(text);
    if (!result.empty()) {
        result[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[0])));
    }
    return result;
}

/** Joins the words into one text separated by ", ", capitalizing each word if asked to. */
std::string joinWords(const std::vector<std::string>& words, bool capitalized) {
    std::string joined;
    for (size_t i = 0; i < words.size(); ++i) {
        if (i > 0) {
            joined += ", ";
        }
        joined += capitalized ? capitalize(words[i]) : words[i];
    }
    return joined;
}

/** Splits 'text' into the words separated by spaces, tabs or commas. */
std::vector<std::string> splitWords(const std::string& text) {
    std::string spaced = text;
    std::replace(spaced.begin(), spaced.end(), ',', ' ');
    std::istringstream stream(spaced);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) {
        words.push_back(word);
    }
    return words;
}

/** Reads 'text' as a whole number written only with digits. Returns false for anything else. */
bool parseWholeNumber(const std::string& text, int& number) {
    if (text.empty() || text.size() > 9) {
        return false;
    }
    for (char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    number = std::stoi(text);
    return true;
}

/** Returns true if 'name' (in lower case) is a computer strategy a tournament may use. */
bool isTournamentStrategy(const std::string& name) {
    return name == "aggressive" || name == "benevolent" || name == "neutral" || name == "cheater";
}

/**
 * Reads the value of a tournament option that takes one whole number between 'low'
 * and 'high'. On failure returns false and describes the problem in 'error'.
 */
bool parseNumberOption(const std::vector<std::string>& values, char option, int low, int high,
                       int& number, std::string& error) {
    std::string label = std::string("-") + option;
    if (values.size() != 1) {
        error = label + " takes exactly one number.";
        return false;
    }
    if (!parseWholeNumber(values[0], number)) {
        error = label + " must be a whole number, but '" + values[0] + "' was given.";
        return false;
    }
    if (number < low || number > high) {
        error = label + " must be between " + std::to_string(low) + " and " +
                std::to_string(high) + ", but " + std::to_string(number) + " was given.";
        return false;
    }
    return true;
}

/**
 * Parses the text after "tournament": the options -M (maps), -P (strategies),
 * -G (games per map) and -D (maximum turns), each given once, in any order. List
 * values are separated by spaces or commas. On success fills 'result'; on failure
 * returns false and describes the first problem found in 'error'.
 */
bool parseTournamentArguments(const std::string& argument, TournamentParameters& result,
                              std::string& error) {
    const std::string optionLetters = "MPGD";
    const char* meanings[4] = {"a list of map files", "a list of strategies",
                               "the number of games per map", "the maximum number of turns"};
    std::vector<std::string> values[4];
    bool given[4] = {false, false, false, false};
    int current = -1;

    for (const std::string& word : splitWords(argument)) {
        if (word[0] == '-') {
            size_t index = std::string::npos;
            if (word.size() == 2) {
                index = optionLetters.find(static_cast<char>(std::toupper(static_cast<unsigned char>(word[1]))));
            }
            if (index == std::string::npos) {
                error = "unknown option '" + word + "' (use -M, -P, -G and -D).";
                return false;
            }
            if (given[index]) {
                error = std::string("option -") + optionLetters[index] + " is given more than once.";
                return false;
            }
            given[index] = true;
            current = static_cast<int>(index);
        } else if (current < 0) {
            error = "'" + word + "' must come after an option (-M, -P, -G or -D).";
            return false;
        } else {
            values[current].push_back(word);
        }
    }

    for (int i = 0; i < 4; ++i) {
        if (values[i].empty()) {
            error = std::string("option -") + optionLetters[i] + " is missing (" + meanings[i] + ").";
            return false;
        }
    }

    // -M: 1 to 5 different map files
    const std::vector<std::string>& maps = values[0];
    if (maps.size() > 5) {
        error = "-M needs 1 to 5 maps, but " + std::to_string(maps.size()) + " were given.";
        return false;
    }
    for (size_t i = 0; i < maps.size(); ++i) {
        for (size_t j = i + 1; j < maps.size(); ++j) {
            if (maps[i] == maps[j]) {
                error = "-M lists the map '" + maps[i] + "' more than once.";
                return false;
            }
        }
    }

    // -P: 2 to 4 different computer strategies
    std::vector<std::string> strategies;
    for (const std::string& word : values[1]) {
        std::string name = toLower(word);
        if (name == "human") {
            error = "-P cannot use 'human': a tournament only plays computer strategies.";
            return false;
        }
        if (!isTournamentStrategy(name)) {
            error = "-P has an unknown strategy '" + word +
                    "' (use aggressive, benevolent, neutral or cheater).";
            return false;
        }
        if (std::find(strategies.begin(), strategies.end(), name) != strategies.end()) {
            error = "-P lists the strategy '" + name + "' more than once.";
            return false;
        }
        strategies.push_back(name);
    }
    if (strategies.size() < 2 || strategies.size() > 4) {
        error = "-P needs 2 to 4 different strategies, but " + std::to_string(strategies.size()) +
                " were given.";
        return false;
    }

    // -G: 1 to 5 games per map, -D: 10 to 50 turns per game
    int games = 0;
    int maxTurns = 0;
    if (!parseNumberOption(values[2], 'G', 1, 5, games, error) ||
        !parseNumberOption(values[3], 'D', 10, 50, maxTurns, error)) {
        return false;
    }

    result = TournamentParameters(maps, strategies, games, maxTurns);
    return true;
}

/** Returns true if 'name' is a command the user is allowed to enter. */
bool isUserCommand(const std::string& name) {
    return name == "loadmap" || name == "validatemap" || name == "addplayer" ||
           name == "gamestart" || name == "replay" || name == "quit" || name == "tournament";
}

/** Returns true if 'name' is a command that only the game itself triggers. */
bool isGameCommand(const std::string& name) {
    return name == "issueorder" || name == "endissueorders" || name == "execorder" ||
           name == "endexecorders" || name == "win";
}

/** Returns true if the user command 'name' must be followed by an argument. */
bool needsArgument(const std::string& name) {
    return name == "loadmap" || name == "addplayer" || name == "tournament";
}

/** Describes the argument that the user command 'name' needs, for error messages. */
std::string argumentDescription(const std::string& name) {
    if (name == "loadmap") {
        return "a map file";
    }
    if (name == "addplayer") {
        return "a player name";
    }
    return "-M <maps> -P <strategies> -G <games> -D <max turns>";
}

} // namespace

// ------------------------------------------------------- TournamentParameters

TournamentParameters::TournamentParameters()
    : maps(new std::vector<std::string>()),
      strategies(new std::vector<std::string>()),
      games(0),
      maxTurns(0) {}

TournamentParameters::TournamentParameters(const std::vector<std::string>& maps,
                                           const std::vector<std::string>& strategies,
                                           int games, int maxTurns)
    : maps(new std::vector<std::string>(maps)),
      strategies(new std::vector<std::string>(strategies)),
      games(games),
      maxTurns(maxTurns) {}

TournamentParameters::TournamentParameters(const TournamentParameters& other)
    : maps(new std::vector<std::string>(*other.maps)),
      strategies(new std::vector<std::string>(*other.strategies)),
      games(other.games),
      maxTurns(other.maxTurns) {}

TournamentParameters& TournamentParameters::operator=(const TournamentParameters& other) {
    if (this != &other) {
        *maps = *other.maps;
        *strategies = *other.strategies;
        games = other.games;
        maxTurns = other.maxTurns;
    }
    return *this;
}

TournamentParameters::~TournamentParameters() {
    delete maps;
    delete strategies;
}

const std::vector<std::string>& TournamentParameters::getMaps() const {
    return *maps;
}

const std::vector<std::string>& TournamentParameters::getStrategies() const {
    return *strategies;
}

int TournamentParameters::getGames() const {
    return games;
}

int TournamentParameters::getMaxTurns() const {
    return maxTurns;
}

std::ostream& operator<<(std::ostream& out, const TournamentParameters& parameters) {
    out << "Tournament mode:\n"
        << "M: " << joinWords(*parameters.maps, false) << "\n"
        << "P: " << joinWords(*parameters.strategies, true) << "\n"
        << "G: " << parameters.games << "\n"
        << "D: " << parameters.maxTurns;
    return out;
}

// ----------------------------------------------------------- TournamentResults

TournamentResults::TournamentResults(const TournamentParameters& parameters)
    : parameters(new TournamentParameters(parameters)), winners(new std::vector<std::string>()) {}

TournamentResults::TournamentResults(const TournamentResults& other)
    : parameters(new TournamentParameters(*other.parameters)),
      winners(new std::vector<std::string>(*other.winners)) {}

TournamentResults& TournamentResults::operator=(const TournamentResults& other) {
    if (this != &other) {
        *parameters = *other.parameters;
        *winners = *other.winners;
    }
    return *this;
}

TournamentResults::~TournamentResults() {
    delete parameters;
    delete winners;
}

bool TournamentResults::recordResult(const std::string& winner) {
    if (getRecordedCount() >= getTotalGames()) {
        return false;
    }
    std::string name = toLower(trim(winner));
    winners->push_back((name.empty() || name == "draw") ? "Draw" : capitalize(name));
    return true;
}

int TournamentResults::getRecordedCount() const {
    return static_cast<int>(winners->size());
}

int TournamentResults::getTotalGames() const {
    return static_cast<int>(parameters->getMaps().size()) * parameters->getGames();
}

std::string TournamentResults::stringToLog() const {
    const size_t mapCount = parameters->getMaps().size();
    const size_t gamesPerMap = static_cast<size_t>(parameters->getGames());

    // Text shown for the game 'column' played on the map 'row'; "-" if it was not played yet.
    auto cellText = [&](size_t row, size_t column) -> std::string {
        size_t index = row * gamesPerMap + column;
        return index < winners->size() ? (*winners)[index] : std::string("-");
    };

    size_t labelWidth = 0;
    for (size_t row = 0; row < mapCount; ++row) {
        labelWidth = std::max(labelWidth, ("Map " + std::to_string(row + 1)).size());
    }
    std::vector<size_t> columnWidths;
    for (size_t column = 0; column < gamesPerMap; ++column) {
        size_t width = ("Game " + std::to_string(column + 1)).size();
        for (size_t row = 0; row < mapCount; ++row) {
            width = std::max(width, cellText(row, column).size());
        }
        columnWidths.push_back(width);
    }

    std::ostringstream report;
    report << std::left;

    // Writes one table cell, padded to the width of its column (the last column is not padded).
    auto writeCell = [&](const std::string& text, size_t column) {
        report << "  ";
        if (column + 1 < gamesPerMap) {
            report << std::setw(static_cast<int>(columnWidths[column]));
        }
        report << text;
    };

    report << *parameters << "\nResults:\n" << std::setw(static_cast<int>(labelWidth)) << "";
    for (size_t column = 0; column < gamesPerMap; ++column) {
        writeCell("Game " + std::to_string(column + 1), column);
    }
    for (size_t row = 0; row < mapCount; ++row) {
        report << "\n" << std::setw(static_cast<int>(labelWidth)) << ("Map " + std::to_string(row + 1));
        for (size_t column = 0; column < gamesPerMap; ++column) {
            writeCell(cellText(row, column), column);
        }
    }
    return report.str();
}

std::ostream& operator<<(std::ostream& out, const TournamentResults& results) {
    out << results.stringToLog();
    return out;
}

// ------------------------------------------------------------------- Command

Command::Command(const std::string& text) : text(text), effect(), tournament(nullptr) {}

Command::Command(const Command& other)
    : text(other.text),
      effect(other.effect),
      tournament(other.tournament != nullptr ? new TournamentParameters(*other.tournament) : nullptr) {}

Command& Command::operator=(const Command& other) {
    if (this != &other) {
        text = other.text;
        effect = other.effect;
        TournamentParameters* copy =
            other.tournament != nullptr ? new TournamentParameters(*other.tournament) : nullptr;
        delete tournament;
        tournament = copy;
    }
    return *this;
}

Command::~Command() {
    delete tournament;
}

const TournamentParameters* Command::getTournamentParameters() const {
    return tournament;
}

void Command::setTournamentParameters(const TournamentParameters& parameters) {
    TournamentParameters* copy = new TournamentParameters(parameters);
    delete tournament;
    tournament = copy;
}

std::string Command::getText() const {
    return text;
}

std::string Command::getName() const {
    std::string cleaned = trim(text);
    size_t end = cleaned.find_first_of(" \t");
    std::string name = cleaned.substr(0, end);
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return name;
}

std::string Command::getArgument() const {
    std::string cleaned = trim(text);
    size_t end = cleaned.find_first_of(" \t");
    if (end == std::string::npos) {
        return "";
    }
    return trim(cleaned.substr(end));
}

std::string Command::getEffect() const {
    return effect;
}

void Command::saveEffect(const std::string& effectText) {
    effect = effectText;
    notify(this);
}

std::string Command::stringToLog() const {
    return "Command's Effect: " + effect;
}

std::ostream& operator<<(std::ostream& out, const Command& command) {
    out << "Command: " << command.text;
    if (!command.effect.empty()) {
        out << " | Effect: " << command.effect;
    }
    return out;
}

// ----------------------------------------------------------- CommandProcessor

CommandProcessor::CommandProcessor(GameEngine* engine) : engine(engine) {}

CommandProcessor::CommandProcessor(const CommandProcessor& other) : engine(other.engine) {
    copyCommands(other);
}

CommandProcessor& CommandProcessor::operator=(const CommandProcessor& other) {
    if (this != &other) {
        clearCommands();
        engine = other.engine;
        copyCommands(other);
    }
    return *this;
}

CommandProcessor::~CommandProcessor() {
    clearCommands();
}

Command* CommandProcessor::getCommand() {
    std::string commandText;
    if (!readCommand(commandText)) {
        return nullptr;
    }
    return saveCommand(commandText);
}

bool CommandProcessor::readCommand(std::string& commandText) {
    std::string line;
    while (std::getline(std::cin, line)) {
        std::string cleaned = trim(line);
        if (!cleaned.empty()) {
            commandText = cleaned;
            return true;
        }
    }
    return false;
}

Command* CommandProcessor::saveCommand(const std::string& commandText) {
    Command* command = new Command(commandText);
    // the new command reports to the same observers as this processor
    for (Observer* observer : *getObservers()) {
        command->attach(observer);
    }
    commands.push_back(command);
    notify(this);
    return command;
}

std::string CommandProcessor::stringToLog() const {
    if (commands.empty()) {
        return "Command: (none)";
    }
    return "Command: " + commands.back()->getText();
}

bool CommandProcessor::validate(Command* command) {
    if (command == nullptr) {
        return false;
    }
    if (engine == nullptr) {
        command->saveEffect("Error: no game is attached to validate this command.");
        return false;
    }

    std::string name = command->getName();
    std::string argument = command->getArgument();
    std::string stateName = engine->getCurrentStateName();

    if (isGameCommand(name)) {
        command->saveEffect("Error: '" + name + "' is triggered by the game and cannot be entered by the user.");
        return false;
    }
    if (!isUserCommand(name)) {
        command->saveEffect("Error: '" + name + "' is not a known command.");
        return false;
    }
    if (needsArgument(name) && argument.empty()) {
        command->saveEffect("Error: '" + name + "' needs an argument (" +
                            argumentDescription(name) + ").");
        return false;
    }
    if (!needsArgument(name) && !argument.empty()) {
        command->saveEffect("Error: '" + name + "' does not take an argument.");
        return false;
    }

    TournamentParameters tournament;
    if (name == "tournament") {
        std::string problem;
        if (!parseTournamentArguments(argument, tournament, problem)) {
            command->saveEffect("Error: invalid tournament command: " + problem);
            return false;
        }
    }

    // A tournament can only be started from the start state; every other command
    // must be one of the commands that the current state accepts.
    bool allowedHere = false;
    if (name == "tournament") {
        allowedHere = (stateName == "start");
    } else {
        std::vector<std::string> allowed = engine->getValidCommands();
        allowedHere = std::find(allowed.begin(), allowed.end(), name) != allowed.end();
    }
    if (!allowedHere) {
        command->saveEffect("Error: '" + name + "' is not valid in state [" + stateName + "].");
        return false;
    }

    if (name == "tournament") {
        command->setTournamentParameters(tournament);
    }
    return true;
}

const std::list<Command*>& CommandProcessor::getCommands() const {
    return commands;
}

void CommandProcessor::print(std::ostream& out) const {
    out << "CommandProcessor with " << commands.size() << " saved command(s)";
    for (const Command* command : commands) {
        out << "\n  " << *command;
    }
}

void CommandProcessor::clearCommands() {
    for (Command* command : commands) {
        delete command;
    }
    commands.clear();
}

void CommandProcessor::copyCommands(const CommandProcessor& other) {
    for (const Command* command : other.commands) {
        commands.push_back(new Command(*command));
    }
}

std::ostream& operator<<(std::ostream& out, const CommandProcessor& processor) {
    processor.print(out);
    return out;
}

// ------------------------------------------------------------- FileLineReader

FileLineReader::FileLineReader(const std::string& fileName) : fileName(fileName), linesRead(0) {
    openAndSkip(0);
}

FileLineReader::FileLineReader(const FileLineReader& other)
    : fileName(other.fileName), linesRead(0) {
    openAndSkip(other.linesRead);
}

FileLineReader& FileLineReader::operator=(const FileLineReader& other) {
    if (this != &other) {
        file.close();
        file.clear();
        fileName = other.fileName;
        linesRead = 0;
        openAndSkip(other.linesRead);
    }
    return *this;
}

FileLineReader::~FileLineReader() {
    file.close();
}

bool FileLineReader::isOpen() const {
    return file.is_open();
}

bool FileLineReader::readLineFromFile(std::string& line) {
    std::string raw;
    while (file.is_open() && std::getline(file, raw)) {
        std::string cleaned = trim(raw);
        if (!cleaned.empty()) {
            line = cleaned;
            ++linesRead;
            return true;
        }
    }
    return false;
}

void FileLineReader::openAndSkip(int linesToSkip) {
    file.open(fileName);
    std::string skipped;
    for (int i = 0; i < linesToSkip; ++i) {
        readLineFromFile(skipped);
    }
}

std::ostream& operator<<(std::ostream& out, const FileLineReader& reader) {
    out << "FileLineReader on \"" << reader.fileName << "\" ("
        << (reader.file.is_open() ? "open" : "not open") << ", " << reader.linesRead
        << " line(s) read)";
    return out;
}

// -------------------------------------------------- FileCommandProcessorAdapter

FileCommandProcessorAdapter::FileCommandProcessorAdapter(GameEngine* engine,
                                                         const std::string& fileName)
    : CommandProcessor(engine), fileReader(new FileLineReader(fileName)) {}

FileCommandProcessorAdapter::FileCommandProcessorAdapter(const FileCommandProcessorAdapter& other)
    : CommandProcessor(other), fileReader(new FileLineReader(*other.fileReader)) {}

FileCommandProcessorAdapter& FileCommandProcessorAdapter::operator=(
    const FileCommandProcessorAdapter& other) {
    if (this != &other) {
        CommandProcessor::operator=(other);
        FileLineReader* newReader = new FileLineReader(*other.fileReader);
        delete fileReader;
        fileReader = newReader;
    }
    return *this;
}

FileCommandProcessorAdapter::~FileCommandProcessorAdapter() {
    delete fileReader;
}

bool FileCommandProcessorAdapter::isReady() const {
    return fileReader->isOpen();
}

bool FileCommandProcessorAdapter::readCommand(std::string& commandText) {
    return fileReader->readLineFromFile(commandText);
}

void FileCommandProcessorAdapter::print(std::ostream& out) const {
    CommandProcessor::print(out);
    out << "\n  Reading from: " << *fileReader;
}
