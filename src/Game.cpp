#include "Game.h"

namespace {

const char SYMBOLS[] = {'X', 'O', '#', '@'};

}

Game::Game(const std::vector<std::string>& names)
    : board(static_cast<int>(names.size())),
      currentPlayer(0),
      state(State::Running),
      winner(-1) {
    for (std::size_t i = 0; i < names.size(); ++i) {
        players.emplace_back(names[i], SYMBOLS[i]);
    }
}

Game::Game(const std::vector<Player>& players, const Board& board, int currentPlayer,
           State state, int winner)
    : players(players),
      board(board),
      currentPlayer(currentPlayer),
      state(state),
      winner(winner) {
    updateWinLine();
}

void Game::updateWinLine() {
    winLine.clear();
    if (state == State::Won && winner >= 0 && winner < static_cast<int>(players.size())) {
        winLine = board.findWinLine(players[winner].getSymbol());
    }
}

Game::MoveResult Game::play(int column) {
    if (state != State::Running) {
        return MoveResult::Invalid;            // Spiel ist schon zu Ende
    }
    Player& player = players[currentPlayer];
    if (!board.placeToken(column, player.getSymbol())) {
        return MoveResult::Invalid;            // ungueltige oder volle Spalte: gleicher Spieler bleibt dran
    }
    if (board.checkWin(player.getSymbol())) {
        state = State::Won;
        winner = currentPlayer;
        player.addWin();
        updateWinLine();
        return MoveResult::Won;
    }
    if (board.isFull()) {
        state = State::Draw;
        return MoveResult::Draw;
    }
    currentPlayer = (currentPlayer + 1) % static_cast<int>(players.size());
    return MoveResult::Ok;
}

const std::vector<Player>& Game::getPlayers() const { return players; }

const Board& Game::getBoard() const { return board; }

int Game::getCurrentPlayer() const { return currentPlayer; }

Game::State Game::getState() const { return state; }

int Game::getWinner() const { return winner; }

bool Game::isFinished() const { return state != State::Running; }

const std::vector<std::pair<int, int>>& Game::getWinLine() const { return winLine; }
