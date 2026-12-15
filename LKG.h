#pragma once
//realizacija LKG i razlicitih varijacija istog neophodnih za zadatak
class LKG {
private:
    static constexpr long long A = 1103515245;
    static constexpr long long C = 12345;
    static constexpr long long M = 2147483648LL; // 2^31

    long long state;

public:
    explicit LKG(long long seed) {
        state = seed;
       
    } // settuje state na seed , pocetno stanje

    long long nextNumber() { // vraca sledece stanje LKG
        state = (A * state + C) % M;
        return state;
    }

    double nextDouble() { // vraca random broj [0,1)
        return static_cast<double>(nextNumber()) / M;
    }

    int nextInRange(int lower, int upper) { // vraca random broj u opsegu zadatom
        long long width = 1LL + upper - lower; // 1LL omogucava long long aritmetiku
        long long number = nextNumber();
        long long offset = number * width / M;

        return static_cast<int>(lower + offset);
    }

    long long getState() const {
        return state;
    } // helper fja, vraca trenutno stanje
};