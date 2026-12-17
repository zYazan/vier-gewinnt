#include "Player.h"

Player::Player(const std::string& name, char symbol)
    : name(name), symbol(symbol), wins(0) {}

const std::string& Player::getName() const { return name; }

char Player::getSymbol() const { return symbol; }

int Player::getWins() const { return wins; }

void Player::addWin() { ++wins; }