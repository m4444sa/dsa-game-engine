#pragma once
#include <iostream>
#include "LKG.h"

class Game {
private:
    int boardSize;
    int xPlayer, yPlayer;
    int score = 0;
    bool coin = false;
    int xCoin = 0, yCoin = 0;
    LKG generator;

public:
    Game(int size, long long seed)
        : boardSize(size), xPlayer(size / 2),
        yPlayer(size / 2), generator(seed) {
    } //postavljamo pocetni polozaj na sredinu table

    // izvrsavanje jedne akcije
    void playFrame(char action) {

        // pomeranje igraca
        switch (action) {
        case 'L': if (xPlayer > 0) --xPlayer; break;
        case 'R': if (xPlayer < boardSize - 1) ++xPlayer; break;
        case 'U': if (yPlayer > 0) --yPlayer; break;
        case 'D': if (yPlayer < boardSize - 1) ++yPlayer; break;
        case '.': break;
        }

        // sakupljanje novcica
        if (coin && xPlayer == xCoin && yPlayer == yCoin) {
            ++score;
            coin = false;
        }

        // generisanje novcica
        if (!coin && generator.nextDouble() < 0.05) {
            xCoin = generator.nextInRange(0, boardSize - 1);
            yCoin = generator.nextInRange(0, boardSize - 1);
            coin = true;
        }
    }

    // poredjenje dva stanja igre
    bool sameState(const Game& other) const {
        return xPlayer == other.xPlayer &&
            yPlayer == other.yPlayer &&
            score == other.score &&
            coin == other.coin &&
            (!coin || (xCoin == other.xCoin &&
                yCoin == other.yCoin)) &&
            generator.getState() == other.generator.getState();
    }

    // ispis stanja igre
    void printState() const {
        std::cout << "Pozicija: (" << xPlayer << ", " << yPlayer << ")\n";
        std::cout << "Poeni: " << score << '\n';

        if (coin)
            std::cout << "Novcic: (" << xCoin << ", " << yCoin << ")\n";
        else
            std::cout << "Nema novcica na tabli.\n";

        std::cout << "Stanje generatora: " << generator.getState() << '\n';
    }
};