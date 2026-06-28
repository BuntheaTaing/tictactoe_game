#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <limits>
#include <random>
#include <deque>
#include <thread>
#include <chrono>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace ANSI {
    const std::string RESET   = "\033[0m";
    const std::string BOLD    = "\033[1m";
    const std::string DIM     = "\033[2m";
    const std::string CLEAR   = "\033[2J\033[H";
    const std::string HIDE    = "\033[?25l";
    const std::string SHOW    = "\033[?25h";

    const std::string CYAN    = "\033[96m";
    const std::string MAGENTA = "\033[95m";
    const std::string YELLOW  = "\033[93m";
    const std::string GREEN   = "\033[92m";
    const std::string RED     = "\033[91m";
    const std::string WHITE   = "\033[97m";
    const std::string GRAY    = "\033[90m";
}

static bool askPlayAgain() {
    std::cout << "\n"
              << "  " << ANSI::DIM
              << "+------------------------------+" << ANSI::RESET << "\n"
              << "  " << ANSI::YELLOW
              << "Play again? (y/n): " << ANSI::RESET;
    std::string input;
    std::getline(std::cin, input);
    std::transform(input.begin(), input.end(), input.begin(), ::tolower);
    return input.find('y') != std::string::npos;
}

static void showTitle() {
    std::cout << ANSI::CLEAR << ANSI::HIDE;
    std::cout << "\n";
    std::cout << "  " << ANSI::BOLD << ANSI::CYAN
              << "*--------------------------------------*\n"
              << "  |          TIC ~ TAC ~ TOE           |\n"
              << "  |         Sliding  Variant           |\n"
              << "  *--------------------------------------*\n"
              << ANSI::RESET << "\n";
}

class Board {
public:
    enum class Cell { EMPTY, X, O };

private:
    std::vector<Cell> grid_;
    std::deque<int> xOrder_;
    std::deque<int> oOrder_;

public:
    Board() : grid_(9, Cell::EMPTY) {}

    int place(int idx, Cell marker) {
        if (idx < 0 || idx > 8 || grid_[idx] != Cell::EMPTY) return -1;

        auto &order = (marker == Cell::X) ? xOrder_ : oOrder_;
        int erased = -1;

        if ((int)order.size() == 3) {
            erased = order.front();
            grid_[erased] = Cell::EMPTY;
            order.pop_front();
        }

        grid_[idx] = marker;
        order.push_back(idx);
        return erased;
    }

    void reset() {
        std::fill(grid_.begin(), grid_.end(), Cell::EMPTY);
        xOrder_.clear();
        oOrder_.clear();
    }

    Cell at(int idx) const { return grid_[idx]; }

    Cell checkWinner() const {
        static const int lines[8][3] = {
            {0,1,2}, {3,4,5}, {6,7,8},
            {0,3,6}, {1,4,7}, {2,5,8},
            {0,4,8}, {2,4,6}
        };
        for (auto &l : lines) {
            if (grid_[l[0]] != Cell::EMPTY &&
                grid_[l[0]] == grid_[l[1]] &&
                grid_[l[1]] == grid_[l[2]]) {
                return grid_[l[0]];
            }
        }
        return Cell::EMPTY;
    }

    std::vector<int> availableMoves() const {
        std::vector<int> moves;
        for (int i = 0; i < 9; ++i)
            if (grid_[i] == Cell::EMPTY) moves.push_back(i);
        return moves;
    }

    int count(Cell marker) const {
        return (marker == Cell::X) ? (int)xOrder_.size() : (int)oOrder_.size();
    }

    int oldest(Cell marker) const {
        auto &order = (marker == Cell::X) ? xOrder_ : oOrder_;
        return order.empty() ? -1 : order.front();
    }

    const std::deque<int>& order(Cell marker) const {
        return (marker == Cell::X) ? xOrder_ : oOrder_;
    }

    struct Snapshot {
        std::vector<Cell> grid;
        std::deque<int> xOrder;
        std::deque<int> oOrder;
    };

    Snapshot snap() const {
        return {grid_, xOrder_, oOrder_};
    }

    void load(const Snapshot &s) {
        grid_ = s.grid;
        xOrder_ = s.xOrder;
        oOrder_ = s.oOrder;
    }

    void render(const std::string &statusLine = "") const {
        auto cellStr = [&](int idx) -> std::string {
            switch (grid_[idx]) {
                case Cell::X: return ANSI::BOLD + ANSI::CYAN + "X" + ANSI::RESET;
                case Cell::O: return ANSI::BOLD + ANSI::MAGENTA + "O" + ANSI::RESET;
                default:     return ANSI::DIM + ANSI::GRAY + std::to_string(idx + 1) + ANSI::RESET;
            }
        };

        auto sep = [] { std::cout << "    +---+---+---+\n"; };
        auto row = [&](int r) {
            std::cout << "    | " << cellStr(r * 3 + 0)
                      << " | " << cellStr(r * 3 + 1)
                      << " | " << cellStr(r * 3 + 2)
                      << " |\n";
        };

        sep();
        row(0);
        sep();
        row(1);
        sep();
        row(2);
        sep();

        if (!statusLine.empty()) {
            std::cout << "\n  " << statusLine << "\n";
        }
    }
};

class Player {
public:
    virtual ~Player() = default;
    virtual std::string name() const = 0;
    virtual Board::Cell marker() const = 0;
    virtual int getMove(const Board &b) = 0;
};

class HumanPlayer : public Player {
    std::string name_;
    Board::Cell marker_;
public:
    HumanPlayer(const std::string &name, Board::Cell m)
        : name_(name), marker_(m) {}

    std::string name()   const override { return name_; }
    Board::Cell marker() const override { return marker_; }

    int getMove(const Board &b) override {
        if (b.count(marker_) == 3) {
            int oldPos = b.oldest(marker_) + 1;
            std::cout << "  " << ANSI::DIM << ANSI::GRAY
                      << "(placing 4th \xE2\x80\x94 position " << oldPos << " will be erased)"
                      << ANSI::RESET << "\n";
        }

        int choice;
        while (true) {
            std::cout << "  " << ANSI::BOLD << ANSI::WHITE
                      << name_ << ANSI::RESET
                      << ", pick " << ANSI::YELLOW << "(1-9)" << ANSI::RESET << ": ";
            std::string input;
            std::getline(std::cin, input);

            bool valid = !input.empty() &&
                std::all_of(input.begin(), input.end(), ::isdigit);
            if (!valid) {
                std::cout << "  " << ANSI::RED << "Enter a number 1-9.\n" << ANSI::RESET;
                continue;
            }

            choice = std::stoi(input) - 1;
            if (choice < 0 || choice > 8) {
                std::cout << "  " << ANSI::RED << "Number must be 1-9.\n" << ANSI::RESET;
                continue;
            }
            if (b.at(choice) != Board::Cell::EMPTY) {
                std::cout << "  " << ANSI::RED << "That cell is taken!\n" << ANSI::RESET;
                continue;
            }
            break;
        }
        return choice;
    }
};

enum class AIDifficulty { EASY, MEDIUM, HARD };

class AIPlayer : public Player {
    std::string name_;
    Board::Cell marker_;
    Board::Cell opponentMarker_;
    AIDifficulty difficulty_;
    std::mt19937 rng_{std::random_device{}()};

public:
    AIPlayer(const std::string &name, Board::Cell m, AIDifficulty diff)
        : name_(name), marker_(m), difficulty_(diff) {
        opponentMarker_ = (marker_ == Board::Cell::X) ? Board::Cell::O : Board::Cell::X;
    }

    std::string name()   const override { return name_; }
    Board::Cell marker() const override { return marker_; }

    int getMove(const Board &b) override {
        std::cout << "  " << ANSI::YELLOW << ANSI::BOLD
                  << name_ << " thinking" << ANSI::RESET;
        std::cout.flush();
        int dots = (difficulty_ == AIDifficulty::EASY) ? 2 :
                   (difficulty_ == AIDifficulty::MEDIUM) ? 4 : 6;
        for (int i = 0; i < dots; ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
            std::cout << " *";
            std::cout.flush();
        }
        std::cout << "\n";

        auto moves = b.availableMoves();
        if (moves.empty()) return -1;

        switch (difficulty_) {
            case AIDifficulty::EASY:
                return easyMove(b, moves);
            case AIDifficulty::MEDIUM:
                return mediumMove(b, moves);
            case AIDifficulty::HARD:
                return hardMove(b, moves);
        }
        return moves[0];
    }

private:
    int easyMove(const Board &b, const std::vector<int> &moves) {
        if (moves.size() == 1) return moves[0];

        if (std::uniform_int_distribution<int>(0, 9)(rng_) < 3) {
            int block = findImmediateBlock(b);
            if (block != -1) return block;
        }

        if (std::uniform_int_distribution<int>(0, 9)(rng_) < 3) {
            if (b.at(4) == Board::Cell::EMPTY) return 4;
        }

        std::uniform_int_distribution<int> dist(0, (int)moves.size() - 1);
        return moves[dist(rng_)];
    }

    int mediumMove(const Board &b, const std::vector<int> &moves) {
        if (moves.size() == 1) return moves[0];

        int win = findImmediateWin(b);
        if (win != -1) return win;

        int block = findImmediateBlock(b);
        if (block != -1) return block;

        std::vector<int> scores;
        int bestScore = std::numeric_limits<int>::min();
        for (int m : moves) {
            int s = evaluateMove(b, m);
            if (s > bestScore) bestScore = s;
            scores.push_back(s);
        }

        std::vector<int> best;
        for (int i = 0; i < (int)moves.size(); ++i)
            if (scores[i] == bestScore) best.push_back(moves[i]);

        std::uniform_int_distribution<int> dist(0, (int)best.size() - 1);
        return best[dist(rng_)];
    }

    int hardMove(const Board &b, const std::vector<int> &moves) {
        if (moves.size() == 1) return moves[0];

        int win = findImmediateWin(b);
        if (win != -1) return win;

        int block = findImmediateBlock(b);
        if (block != -1) return block;

        int bestScore = std::numeric_limits<int>::min();
        std::vector<int> bestMoves;

        for (int m : moves) {
            Board sim = b;
            sim.place(m, marker_);
            int score = minimax(sim, 0, false, 6);
            if (score > bestScore) {
                bestScore = score;
                bestMoves.clear();
                bestMoves.push_back(m);
            } else if (score == bestScore) {
                bestMoves.push_back(m);
            }
        }

        std::uniform_int_distribution<int> dist(0, (int)bestMoves.size() - 1);
        return bestMoves[dist(rng_)];
    }

    int findImmediateWin(const Board &b) const {
        auto moves = b.availableMoves();
        for (int m : moves) {
            Board sim = b;
            sim.place(m, marker_);
            if (sim.checkWinner() == marker_) return m;
        }
        return -1;
    }

    int findImmediateBlock(const Board &b) const {
        auto moves = b.availableMoves();
        for (int m : moves) {
            Board sim = b;
            sim.place(m, opponentMarker_);
            if (sim.checkWinner() == opponentMarker_) return m;
        }
        return -1;
    }

    int evaluateMove(const Board &b, int move) const {
        int score = 0;

        if (move == 4) score += 3;
        if (move == 0 || move == 2 || move == 6 || move == 8) score += 2;
        if (move == 1 || move == 3 || move == 5 || move == 7) score += 1;

        Board sim = b;
        sim.place(move, marker_);

        static const int lines[8][3] = {
            {0,1,2}, {3,4,5}, {6,7,8},
            {0,3,6}, {1,4,7}, {2,5,8},
            {0,4,8}, {2,4,6}
        };

        for (auto &l : lines) {
            int ourCount = 0, oppCount = 0;
            for (int i = 0; i < 3; ++i) {
                if (sim.at(l[i]) == marker_) ourCount++;
                if (sim.at(l[i]) == opponentMarker_) oppCount++;
            }
            if (ourCount == 2 && oppCount == 0) score += 5;
            if (oppCount == 2 && ourCount == 1) score += 4;
            if (ourCount == 1 && oppCount == 0) score += 1;
        }

        return score;
    }

    int minimax(Board &b, int depth, bool isMaximizing, int maxDepth) {
        Board::Cell winner = b.checkWinner();
        if (winner == marker_)         return 10 - depth;
        if (winner == opponentMarker_) return depth - 10;
        if (depth >= maxDepth)         return 0;

        auto moves = b.availableMoves();
        if (moves.empty()) return 0;

        if (isMaximizing) {
            int best = std::numeric_limits<int>::min();
            for (int m : moves) {
                Board sim = b;
                sim.place(m, marker_);
                int score = minimax(sim, depth + 1, false, maxDepth);
                if (score > best) best = score;
            }
            return best;
        } else {
            int best = std::numeric_limits<int>::max();
            for (int m : moves) {
                Board sim = b;
                sim.place(m, opponentMarker_);
                int score = minimax(sim, depth + 1, true, maxDepth);
                if (score < best) best = score;
            }
            return best;
        }
    }
};

struct Scoreboard {
    int xWins = 0;
    int oWins = 0;

    void show() const {
        std::cout << "  " << ANSI::DIM
                  << "+---------------------------+" << ANSI::RESET << "\n"
                  << "  |    "
                  << ANSI::BOLD << ANSI::CYAN << "X: " << xWins << ANSI::RESET
                  << "         "
                  << ANSI::BOLD << ANSI::MAGENTA << "O: " << oWins << ANSI::RESET
                  << "    |\n"
                  << "  " << ANSI::DIM
                  << "+---------------------------+" << ANSI::RESET << "\n";
    }

    void reset() { xWins = oWins = 0; }
};

class Game {
    Board          board_;
    Scoreboard     scoreboard_;
    Player*        players_[2] = {nullptr, nullptr};
    int            currentPlayerIdx_ = 0;

    std::vector<std::unique_ptr<Player>> ownedPlayers_;

public:
    ~Game() = default;

    void run() {
        while (true) {
            showTitle();
            scoreboard_.show();

            int mode = selectMode();
            if (mode == 0) {
                std::cout << "  " << ANSI::GREEN << ANSI::BOLD
                          << "Thanks for playing!\n" << ANSI::RESET << ANSI::SHOW;
                break;
            }

            int diff = 0;
            if (mode == 2) {
                diff = selectDifficulty();
                if (diff == 0) continue;
            }

            setupPlayers(mode, diff);

            bool playing = true;
            while (playing) {
                playRound();
                if (!askPlayAgain()) {
                    playing = false;
                }
            }

            ownedPlayers_.clear();
            players_[0] = players_[1] = nullptr;
            scoreboard_.reset();
        }
    }

private:
    int selectMode() {
        std::cout << "\n"
                  << "  " << ANSI::BOLD << ANSI::WHITE
                  << "MODE\n" << ANSI::RESET
                  << "  " << ANSI::DIM
                  << "+-----------------------------+" << ANSI::RESET << "\n"
                  << "  " << ANSI::CYAN << "  1" << ANSI::RESET
                  << "  Player vs Player\n"
                  << "  " << ANSI::MAGENTA << "  2" << ANSI::RESET
                  << "  Player vs AI\n"
                  << "  " << ANSI::GRAY << "  0" << ANSI::RESET
                  << "  Quit\n"
                  << "\n"
                  << "  " << ANSI::YELLOW << "Choice: " << ANSI::RESET;

        std::string input;
        std::getline(std::cin, input);
        if (input == "1") return 1;
        if (input == "2") return 2;
        if (input == "0") return 0;
        return 1;
    }

    int selectDifficulty() {
        while (true) {
            std::cout << "\n"
                      << "  " << ANSI::BOLD << ANSI::WHITE
                      << "AI DIFFICULTY\n" << ANSI::RESET
                      << "  " << ANSI::DIM
                      << "+-----------------------------+" << ANSI::RESET << "\n"
                      << "  " << ANSI::GREEN << "  1" << ANSI::RESET
                      << "  Easy   (random)\n"
                      << "  " << ANSI::YELLOW << "  2" << ANSI::RESET
                      << "  Medium (heuristic)\n"
                      << "  " << ANSI::RED << "  3" << ANSI::RESET
                      << "  Hard   (minimax)\n"
                      << "  " << ANSI::GRAY << "  0" << ANSI::RESET
                      << "  Back\n"
                      << "\n"
                      << "  " << ANSI::YELLOW << "Choice: " << ANSI::RESET;

            std::string input;
            std::getline(std::cin, input);
            if (input == "1") return 1;
            if (input == "2") return 2;
            if (input == "3") return 3;
            if (input == "0") return 0;
        }
    }

    void setupPlayers(int mode, int diff) {
        if (mode == 1) {
            auto p1 = std::make_unique<HumanPlayer>("Player 1", Board::Cell::X);
            auto p2 = std::make_unique<HumanPlayer>("Player 2", Board::Cell::O);
            players_[0] = p1.get();
            players_[1] = p2.get();
            ownedPlayers_.push_back(std::move(p1));
            ownedPlayers_.push_back(std::move(p2));
        } else {
            AIDifficulty aDiff;
            std::string diffName;
            switch (diff) {
                case 1: aDiff = AIDifficulty::EASY;   diffName = "AI (Easy)";   break;
                case 2: aDiff = AIDifficulty::MEDIUM; diffName = "AI (Medium)"; break;
                default: aDiff = AIDifficulty::HARD;  diffName = "AI (Hard)";   break;
            }

            std::cout << "\n"
                      << "  " << ANSI::WHITE << ANSI::BOLD
                      << "YOUR MARKER\n" << ANSI::RESET
                      << "  " << ANSI::DIM
                      << "+-----------------------------+" << ANSI::RESET << "\n"
                      << "  " << ANSI::CYAN << "  X" << ANSI::RESET
                      << "  (go first)\n"
                      << "  " << ANSI::MAGENTA << "  O" << ANSI::RESET
                      << "  (go second)\n"
                      << "\n"
                      << "  " << ANSI::YELLOW << "Marker: " << ANSI::RESET;
            std::string markerChoice;
            std::getline(std::cin, markerChoice);
            std::transform(markerChoice.begin(), markerChoice.end(),
                           markerChoice.begin(), ::toupper);

            bool humanIsX = (markerChoice.find('O') == std::string::npos);

            if (humanIsX) {
                auto p1 = std::make_unique<HumanPlayer>("You", Board::Cell::X);
                auto p2 = std::make_unique<AIPlayer>(diffName, Board::Cell::O, aDiff);
                players_[0] = p1.get();
                players_[1] = p2.get();
                ownedPlayers_.push_back(std::move(p1));
                ownedPlayers_.push_back(std::move(p2));
            } else {
                auto p1 = std::make_unique<AIPlayer>(diffName, Board::Cell::X, aDiff);
                auto p2 = std::make_unique<HumanPlayer>("You", Board::Cell::O);
                players_[0] = p1.get();
                players_[1] = p2.get();
                ownedPlayers_.push_back(std::move(p1));
                ownedPlayers_.push_back(std::move(p2));
            }
        }
    }

    bool playRound() {
        board_.reset();
        currentPlayerIdx_ = 0;

        while (true) {
            renderState();

            Player *cur = players_[currentPlayerIdx_];
            int move = cur->getMove(board_);

            int erased = board_.place(move, cur->marker());

            if (erased != -1) {
                std::cout << "  " << ANSI::DIM << ANSI::GRAY
                          << "(old mark at " << (erased + 1) << " erased)"
                          << ANSI::RESET << "\n";
            }

            Board::Cell winner = board_.checkWinner();
            if (winner != Board::Cell::EMPTY) {
                renderState();
                announceWinner(winner);
                updateScore(winner);
                return true;
            }

            if (board_.availableMoves().empty()) {
                renderState();
                announceDraw();
                board_.reset();
                currentPlayerIdx_ = 0;
                std::this_thread::sleep_for(std::chrono::milliseconds(800));
                continue;
            }

            currentPlayerIdx_ = (currentPlayerIdx_ + 1) % 2;
        }
    }

    void renderState() {
        std::cout << ANSI::CLEAR;
        showTitle();
        scoreboard_.show();

        Player *cur = players_[currentPlayerIdx_];
        std::string markerStr = (cur->marker() == Board::Cell::X)
            ? ANSI::BOLD + ANSI::CYAN + "X" + ANSI::RESET
            : ANSI::BOLD + ANSI::MAGENTA + "O" + ANSI::RESET;

        int xCnt = board_.count(Board::Cell::X);
        int oCnt = board_.count(Board::Cell::O);
        std::string info = ANSI::DIM + ANSI::GRAY + "[ "
                         + ANSI::CYAN + "X:" + std::to_string(xCnt) + ANSI::RESET
                         + ANSI::DIM + ANSI::GRAY + " | "
                         + ANSI::MAGENTA + "O:" + std::to_string(oCnt) + ANSI::RESET
                         + ANSI::DIM + ANSI::GRAY + " ]" + ANSI::RESET;

        std::string status = ANSI::BOLD + std::string(ANSI::WHITE)
                           + cur->name()
                           + ANSI::RESET + " (" + markerStr + ")  " + info;
        board_.render(status);
    }

    void announceWinner(Board::Cell winner) {
        std::string winnerName;
        std::string color;
        if (winner == Board::Cell::X) {
            winnerName = (players_[0]->marker() == Board::Cell::X)
                            ? players_[0]->name() : players_[1]->name();
            color = ANSI::CYAN;
        } else {
            winnerName = (players_[0]->marker() == Board::Cell::O)
                            ? players_[0]->name() : players_[1]->name();
            color = ANSI::MAGENTA;
        }
        std::cout << "\n"
                  << "  " << ANSI::BOLD << color
                  << "*** " << winnerName << " wins! ***\n"
                  << ANSI::RESET;
    }

    void announceDraw() {
        std::cout << "\n"
                  << "  " << ANSI::BOLD << ANSI::YELLOW
                  << "--- Draw! Resetting board... ---\n"
                  << ANSI::RESET;
    }

    void updateScore(Board::Cell winner) {
        if (winner == Board::Cell::X) scoreboard_.xWins++;
        else                          scoreboard_.oWins++;
    }
};

int main() {
#ifdef _WIN32
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
#endif

    Game game;
    game.run();

    std::cout << ANSI::SHOW;
    return 0;
}
