#pragma once

#include "LKG.h"

// odnosi se na drugi deo prvog zahteva zadatka
// zaglavlje se bavi generisanjem odluka igraca tokom igre 

//koristim nextDouble() funkciju iz LKG.h jer ona daje broj iz raspona [0,1)
class Player {
private:

    LKG generator;

    //parametri neophodni za formiranje odluka
    double p;
    double a;
    double b;

    //bool - definise aktivnost igraca
    bool active;

    //cuvanje prethodne akcije
    char previousAction;

public:

    //konstruktor i settovanje parametara u njega
    Player(long long seed, double p, double a, double b,
        char previousAction = '.')
        : generator(seed), p(p), a(a), b(b),
        active(true), previousAction(previousAction) {
    }

    //odluka o radnji , vraca radnju nakon sto je izvrsena kao previousAction
    char nextAction() {

        //neaktivnost daje uvek '.', ako u<b prelazi u aktivan rezim
        if (!active) {
            if (generator.nextDouble() < b) {
                active = true;
            } // aktiviranje pri uslovu u<b

            previousAction = '.'; // uvek je . u neakt stanju
            return previousAction; //radnja je uradjena, returnuje radnju
        }

        //u1 odlucuje o prelasku u neaktivno stanje
        double u1 = generator.nextDouble();

        if (u1 < a) {
            active = false;
            previousAction = '.';
            return previousAction;
        }

        //u2 odlucuje o ponavljanju prethodne akcije
        double u2 = generator.nextDouble();

        if (u2 < p) {
            return previousAction;
        }

        //u3 odlucuje o novoj akciji
        double u3 = generator.nextDouble();

        if (u3 < 0.4) {
            previousAction = '.';
        }
        else if (u3 < 0.55) {
            previousAction = 'L';
        }
        else if (u3 < 0.7) {
            previousAction = 'R';
        }
        else if (u3 < 0.85) {
            previousAction = 'U';
        }
        else {
            previousAction = 'D';
        }

        return previousAction;
    }
};