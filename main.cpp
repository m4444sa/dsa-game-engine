#include <iostream>
#include <fstream>

#include "Game.h"

struct KeyFrame {
    int frame;
    Game game{ 1, 0 };
};

struct Replay {
    char* moves = nullptr;
    int frameCount = 0;
    KeyFrame* keyFrames = nullptr;
    long long keyFrameCount = 0;
    int boardSize = 0;
    long long gameSeed = 0;
    int policy = 0;
    int period = 1;
};


#include "Search.h"
#include "Player.h"
#include "LZW.h"

void finishInputLine() { //refreshuje buffer
    std::cin.clear();
    char character;
    while (std::cin.get(character) && character != '\n') {
        // preskoci preostale znakove do kraja reda.
    }
};
//error handling podataka iz txt datoyteke, visak podataka ako se desi
bool validEnd(std::istream& input) {
    if (&input == &std::cin)
        return true; //ako je sa tastature

    // jedna tekstualna datoteka sadrzi podatke za jednu operaciju.
    input >> std::ws;
    if (input.eof() && !input.bad())
        return true;
    std::cerr << "Visak podataka ili greska pri citanju TXT datoteke.\n";
    return false;
}

//ime fajla error handling
bool readFileName(std::istream& input, char* name) {
    if (!input.getline(name, 256))
        return false;
    return name[0] != '\0';
}


// igranje partije. ulaz moze biti tastatura ili tekstualna datoteka.
char* playGame(std::istream& input, char* actions, int& boardSize,
    int& frameCount, long long& gameSeed) {
    int size, n, firstFrame, lastFrame;
    long long seed, playerSeed;
    double p, a, b;
    if (&input == &std::cin) {
        std::cout << "Unesi M i N, seme igre i igraca, p a b, pa f1 i f2:\n";
    }//unos

    if (!(input >> size >> n >> seed >> playerSeed
        >> p >> a >> b >> firstFrame >> lastFrame)) {
        std::cerr << "Greska pri citanju podataka.\n";
        return actions; //  ako je greska, vraca prethodni niz actions
    }

    if (size <= 0 || n <= 0 ||
        !(p >= 0 && p <= 1 && a >= 0 && a <= 1 && b >= 0 && b <= 1) ||
        firstFrame < 1 || firstFrame > lastFrame || lastFrame > n) {
        std::cerr << "Neispravni podaci za partiju.\n";
        return actions;
    }

    if (!validEnd(input))
        return actions;

    Game game(size, seed);//pravi objekte game i player
    Player player(playerSeed, p, a, b);
    char* newActions = new char[n];//alokacija niza

    int idle = 0, left = 0, right = 0, up = 0, down = 0;//counteri
    for (int i = 0; i < n; ++i) {
        char action = player.nextAction(); //bira se sledeca akcija
        newActions[i] = action;
        game.playFrame(action); // odigra
        switch (action) {
        case '.': ++idle;  break;
        case 'L': ++left;  break;
        case 'R': ++right; break;
        case 'U': ++up;    break;
        case 'D': ++down;  break;
        }
    }

    // pamti ovu partiju da kasnije moze da se sacuva
    delete[] actions; //oslobadja prethodni niz
    actions = newActions; //stavlja novi
    boardSize = size;
    frameCount = n;
    gameSeed = seed;
    std::cout << "\nUcestalost akcija:\n"
        << ".: " << idle << '\n'
        << "L: " << left << '\n'
        << "R: " << right << '\n'
        << "U: " << up << '\n'
        << "D: " << down << '\n';
    game.printState();
    std::cout << "Akcije od frejma " << firstFrame
        << " do frejma " << lastFrame << ": ";
    for (int i = firstFrame - 1; i < lastFrame; ++i) {
        std::cout << actions[i];
    }

    std::cout << '\n';
    return actions;
}

// Upis jednog broja u zaglavlje datoteke, bajt po bajt.
void writeNumber(std::ofstream& file,
    unsigned long long number, int byteCount) {
    for (int i = 0; i < byteCount; ++i) {//dok se ne potrose bajtovi
        char byte = static_cast<char>(number & 255); //poslednjih 8 bitova
        file.write(&byte, 1);//upisem u fajl
        number >>= 8; //pomeraj za 8 udesno
    }
}

// citanje broja koji je upisala funkcija writeNumber.
bool readNumber(std::ifstream& file,
    unsigned long long& number, int byteCount) {
    number = 0;
    for (int i = 0; i < byteCount; ++i) { //svki bajt
        int byte = file.get();
        if (byte < 0) {
            return false; //neuspeh
        }

        unsigned long long byteValue = byte;
        int shift = 8 * i;
        number = number | (byteValue << shift); //dodaje na broj
    }

    return true;
}

// cuvanje odigrane partije u binarnu datoteku.
void saveGame(std::istream& input, const char* actions,
    int boardSize, int frameCount, long long gameSeed) {
    if (actions == nullptr) {
        std::cerr << "Prvo odigraj partiju.\n";
        return;
    }

    char fileName[256];
    if (&input == &std::cin) {
        std::cout << "Ime datoteke za cuvanje: ";
    }

    if (!readFileName(input, fileName)) {
        std::cerr << "Neispravno ime datoteke.\n";
        return;
    } //unosi se ime datoteke..

    int firstCode, lastCode;
    if (&input == &std::cin) {
        std::cout << "Unesi prvi i poslednji kod za ispis (0 do 4095): ";
    } //prvi i poslednji kod


    if (!(input >> firstCode >> lastCode) ||
        firstCode < 0 || firstCode > lastCode || lastCode > 4095) {
        std::cerr << "Neispravan opseg kodova.\n";
        return;
    }
    //provera ako je txt
    if (!validEnd(input))
        return;

    //ostream se napravi
    std::ofstream file(fileName, std::ios::binary);
    if (!file) {
        std::cerr << "Datoteka ne moze da se otvori za upis.\n";
        return;
    }

    // zaglavlje:  seed igre, M i N.
    writeNumber(file, gameSeed, 8); //broj bajtova prema tipu podatka
    writeNumber(file, boardSize, 4);
    writeNumber(file, frameCount, 4);

    //  kompresovane akcije.
    static Encoder encoder;
    bool success = encoder.encode(actions, frameCount, file); //upis kodova
    file.close();
    if (!success || file.fail()) {
        std::cerr << "Greska pri upisu datoteke.\n";
        return;
    }

    long long compressedSize = encoder.getCompressedSize(); //broj bajtova posle kompresije
    std::cout << "Partija je sacuvana.\n"
        << "Pre kompresije: " << frameCount << " bajtova\n"
        << "Posle kompresije: " << compressedSize << " bajtova\n"
        << "Stepen kompresije (pre / posle): "
        << static_cast<double>(frameCount) / compressedSize << '\n'
        << "Broj ponistavanja recnika: "
        << encoder.getResetCount() << '\n';
    encoder.printDictionary(actions, firstCode, lastCode);
}//informacije

//definisanje politike
bool needsKeyFrame(const char* moves, int i, int policy, int period) {
    if (policy == 0) {
        return (i + 1) % period == 0; //periodicno
    }

    return i > 0 && moves[i] != moves[i - 1]; //postoji prethodna akcija, 
    //trenutna akcija se razlikuje od prethodne
}


// ucitavabje akcija i poredjenje sa poslednjom odigranom partijom.
void loadGame(std::istream& input, const char* played,
    int playedCount, Replay& loaded) {
    char fileName[256];

    //ucitavanje imena datoteke
    if (&input == &std::cin) {
        std::cout << "Ime datoteke za ucitavanje: ";
    }

    if (!readFileName(input, fileName)) {
        std::cerr << "Neispravno ime datoteke.\n";
        return;
    }

    // 
    std::ifstream file(fileName, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Datoteka ne moze da se otvori za citanje.\n";
        return;
    }

    // zaglavjlje citamo istim redom kojim je upisano.
    unsigned long long seed, size, frames;
    if (!readNumber(file, seed, 8) ||
        !readNumber(file, size, 4) ||
        !readNumber(file, frames, 4) ||
        size == 0 || size > 2147483647 ||
        frames == 0 || frames > 2147483647) {
        std::cerr << "Neispravno zaglavlje datoteke.\n";
        return;
    }

    //politika
    int policy;
    int period = 1;
    if (&input == &std::cin) {
        std::cout << "0. Na svakih T frejmova\n"
            << "1. Pri promeni akcije\n"
            << "Izaberi politiku: ";
    }

    if (!(input >> policy) || (policy != 0 && policy != 1)) {
        std::cerr << "Unesi 0 ili 1.\n";
        return;
    }

    //periodicno
    if (policy == 0) {
        if (&input == &std::cin) {
            std::cout << "Unesi T: ";
        }

        if (!(input >> period) || period <= 0) {
            std::cerr << "T mora biti pozitivan ceo broj.\n";
            return;
        } //greska
    }

    if (!validEnd(input))
        return;

    //setup parametara
    int boardSize = static_cast<int>(size);
    int frameCount = static_cast<int>(frames);
    long long gameSeed = static_cast<long long>(seed);
    char* moves = nullptr;
    KeyFrame* keyFrames = nullptr; //niz kljucnih snimaka
    long long keyFrameCount = 1;  // jedno mesto za frejm 0.
    bool same = played != nullptr && playedCount == frameCount;
    try {//decoder puni niz moves
        moves = new char[frameCount];
        Decoder decoder;
        if (!decoder.decode(file, moves, frameCount)) { //decode popuni moves
            std::cerr << "Greska pri dekompresiji.\n";
            delete[] moves;
            return;
        }

        // proverava akcije, poredimo nizove i brojimo snimke.
        for (int i = 0; i < frameCount; ++i) {
            char action = moves[i];
            if (action != '.' && action != 'L' && action != 'R' &&
                action != 'U' && action != 'D') {
                std::cerr << "Nepoznata akcija u datoteci.\n";
                delete[] moves;
                return;
            }

            //da li se ucitani potez poklapa sa odigranim
            if (same && played[i] != action) {
                same = false;
            }
            //kljucne snimke i broji
            if (needsKeyFrame(moves, i, policy, period)) {
                ++keyFrameCount;
            }
        }
        //setup za kljucne snimke
        keyFrames = new KeyFrame[keyFrameCount];
        Game game(boardSize, gameSeed);
        keyFrames[0] = { 0, game };

        long long saved = 1;

        // svaku akciju izvrsavamo jednom, a snimak cuvamo posle akcije.
        for (int i = 0; i < frameCount; ++i) {
            game.playFrame(moves[i]);
            if (needsKeyFrame(moves, i, policy, period)) {
                keyFrames[saved] = { i + 1, game };
                ++saved;
            }
        }
    }
    catch (...) {
        delete[] moves;
        delete[] keyFrames;
        std::cerr << "Ucitavanje partije nije uspelo.\n";
        return;
    }

    // prethodnu  partiju menjamo tek kada je nova spremna.
    delete[] loaded.moves;
    delete[] loaded.keyFrames;
    //ucitana igra
    loaded.moves = moves;
    loaded.frameCount = frameCount;
    loaded.keyFrames = keyFrames;
    loaded.keyFrameCount = keyFrameCount;
    loaded.boardSize = boardSize;
    loaded.gameSeed = gameSeed;
    loaded.policy = policy;
    loaded.period = period;
    std::cout << "Partija je ucitana.\n";
    //ako je bila igrana
    if (played != nullptr) {
        if (same) {
            std::cout << "Akcije se poklapaju.\n";
        }
        else {
            std::cout << "Akcije se razlikuju.\n";
        } //nije dobra dekompresija ili nije ista igra
    }

    std::cout << "Broj kljucnih snimaka: "
        << keyFrameCount << '\n';
}



Game replayFrom(const Replay& replay, long long index, int frame) {//dolazi do stanja u zeljenom frejmu
    const KeyFrame& start = replay.keyFrames[index]; //snimak posle index poteza od kog pocinjem
    Game game = start.game; //kopija igre  
    for (int i = start.frame; i < frame; ++i) {
        game.playFrame(replay.moves[i]); //odigram do zeljenog framea
    }

    return game;
}

//pocinje gde je replay from zavrsio
bool continueGame(std::istream& input, Replay& replay,
    int frame, long long index, Game game, char*& actions) {
    long long playerSeed;
    int newFrames;
    double p, a, b;
    if (&input == &std::cin) {
        std::cout << "Unesi novo seme igraca i broj novih frejmova: ";
    }//unos

    if (!(input >> playerSeed >> newFrames) ||
        newFrames <= 0 || newFrames > 2147483647 - frame) {
        std::cerr << "Neispravno seme ili broj frejmova.\n";
        return false;
    }//greska

    if (&input == &std::cin) {
        std::cout << "Unesi p, a i b za nastavak: ";
    }//unos

    if (!(input >> p >> a >> b) ||
        !(p >= 0 && p <= 1 && a >= 0 && a <= 1 && b >= 0 && b <= 1)) {
        std::cerr << "Verovatnoce moraju biti od 0 do 1.\n";
        return false;
    }//greska

    if (!validEnd(input))
        return false;//provera

    int totalFrames = frame + newFrames; //nova igra, broj njenih frejmova
    long long kept = index + 1;  // broj starih snimaka do frejma f.
    long long count = kept;
    char* moves = nullptr; //niz pokreta
    KeyFrame* keyFrames = nullptr; //niz kljucnih snimaka
    try {
        // zadrzavamo prvih f akcija.
        moves = new char[totalFrames];
        for (int i = 0; i < frame; ++i) {
            moves[i] = replay.moves[i]; //kopiranje starih f akcija
        }

        char previousAction = '.';//init
        if (frame > 0) {
            previousAction = moves[frame - 1];
        }//odredjujem prethodnu akciju
        Player player(playerSeed, p, a, b, previousAction);//nov igrac

        // generisemo nove akcije i brojimo koliko snimaka treba.
        for (int i = frame; i < totalFrames; ++i) {
            moves[i] = player.nextAction();
            if (needsKeyFrame(moves, i, replay.policy, replay.period)) {
                ++count;
            }
        }

        keyFrames = new KeyFrame[count];
        for (long long i = 0; i < kept; ++i) {
            keyFrames[i] = replay.keyFrames[i];
        }

        // game vec sadrzi stanje igre posle frejma f.
        long long saved = kept;
        for (int i = frame; i < totalFrames; ++i) {
            game.playFrame(moves[i]); //igranje nadalje
            if (needsKeyFrame(moves, i, replay.policy, replay.period)) {
                keyFrames[saved] = { i + 1, game }; //cuvanje kljucnih snimaka
                ++saved;
            }
        }
    }
    catch (...) {
        delete[] moves;
        delete[] keyFrames;
        std::cerr << "Nastavak igre nije uspeo.\n";
        return false;
    }

    // posebna kopija za cuvanje ostaje dostupna i posle ucitavanja druge partije.
    char* played;
    try {
        played = new char[totalFrames];
    }
    catch (...) {
        delete[] moves;
        delete[] keyFrames;
        std::cerr << "Nema dovoljno memorije za nastavak.\n";
        return false;
    }
    //kopija, azurira se kao da je poslednja odigrana partija
    for (int i = 0; i < totalFrames; ++i) {
        played[i] = moves[i];
    }

    delete[] actions;
    actions = played;
    delete[] replay.moves;
    delete[] replay.keyFrames;
    replay.moves = moves;
    replay.frameCount = totalFrames;
    replay.keyFrames = keyFrames;
    replay.keyFrameCount = count;
    std::cout << "Novi broj frejmova: " << totalFrames << '\n';
    game.printState();
    return true;
}

bool analyzeSearches(std::istream& input, const Replay& loaded); //potpis

bool reviewGame(std::istream& input, Replay& replay, char*& actions) {
    if (replay.keyFrameCount == 0) {
        std::cerr << "Prvo ucitaj partiju.\n";
        return false;
    }//da li ima ucitanu partiju
    int frame;
    if (&input == &std::cin) {
        std::cout << "Unesi frejm od 0 do "
            << replay.frameCount << ": ";
    }//koji fejm

    if (!(input >> frame) || frame < 0 || frame > replay.frameCount) {
        std::cerr << "Neispravan frejm.\n";
        return false;
    }// da li je unet dobar frame


    long long comparisons; //broj poredjenja 
    long long index = binarySearch(replay, frame, comparisons); //trazim poslednji snimak do frejma datog
    Game rewound = replayFrom(replay, index, frame);//premotana
    Game fromBeginning = replayFrom(replay, 0, frame);//ispocetka
    rewound.printState();//stanje premotane

    std::cout << "Od kljucnog snimka odigrano: "
        << frame - replay.keyFrames[index].frame << '\n';
    std::cout << "Od pocetka odigrano: " << frame << '\n';
    if (!rewound.sameState(fromBeginning)) {
        std::cerr << "Stanja se razlikuju.\n";
        return false;
    }

    std::cout << "Stanja se poklapaju.\n";
    if (!analyzeSearches(input, replay)) {
        return false;
    }

    int resume;
    if (&input == &std::cin) {
        std::cout << "Nastavi igru od ovog frejma? (1 da, 0 ne): ";
    }

    if (!(input >> resume) || (resume != 0 && resume != 1)) {
        std::cerr << "Unesi 0 ili 1.\n";
        return false;
    }

    if (resume == 0 && !validEnd(input))
        return false;
    if (resume == 1) {
        return continueGame(input, replay, frame, index, rewound, actions);
    }

    return false;
}

// isti seed daje iste zahteve za obe politike.
void measureSearches(const Replay& replay, int queries, long long seed) {
    LKG requests(seed);//generator

    //zbir i maksimum
    long long binarySum = 0, sequentialSum = 0;
    long long binaryMax = 0, sequentialMax = 0;

    //bira se jedan frejm q puta
    for (int i = 0; i < queries; ++i) {
        int frame = requests.nextInRange(0, replay.frameCount);//random frmae
        long long b, s;
        long long first = binarySearch(replay, frame, b);
        long long second = sequentialSearch(replay, frame, s);
        if (first != second) {
            std::cerr << "Pretrage su pronasle razlicite snimke.\n";
            return;
        }

        binarySum += b; //broj poredjenja su b i s
        sequentialSum += s;
        if (b > binaryMax)
            binaryMax = b;
        if (s > sequentialMax)
            sequentialMax = s;
    }

    std::cout << "Broj kljucnih snimaka: " << replay.keyFrameCount << '\n'
        << "Binarna: prosek " << double(binarySum) / queries
        << ", maksimum " << binaryMax << '\n'
        << "Sekvencijalna: prosek " << double(sequentialSum) / queries
        << ", maksimum " << sequentialMax << '\n';
}

bool analyzeSearches(std::istream& input, const Replay& loaded) {
    if (loaded.keyFrameCount == 0) {
        std::cerr << "Prvo ucitaj partiju.\n";
        return false;
    }

    int queries; //dobice vrednost unosom
    int period = loaded.period; // period ako ga ima
    long long seed;
    if (&input == &std::cin) {
        std::cout << "Unesi broj zahteva Q i seme generatora zahteva: ";
    }

    if (!(input >> queries >> seed) || queries <= 0) {
        std::cerr << "Unesi pozitivan Q i celobrojno seme.\n";
        return false;
    } //unos
    if (loaded.policy == 1) { //periodicno
        if (&input == &std::cin) {
            std::cout << "Unesi T za periodicne snimke: ";
        }

        if (!(input >> period) || period <= 0) {
            std::cerr << "T mora biti pozitivan ceo broj.\n";
            return false;
        }
    }

    // za drugu politiku pretrazi su potrebni samo brojevi frejmova.
    Replay other; //privremeni objekat, priprema brojeve snimaka za 2. politiku
    other.frameCount = loaded.frameCount;
    other.policy = 1 - loaded.policy; //druga politika snimanja
    other.keyFrameCount = 1;
    for (int i = 0; i < loaded.frameCount; ++i) {
        if (needsKeyFrame(loaded.moves, i, other.policy, period))
            ++other.keyFrameCount;
    }

    other.keyFrames = new KeyFrame[other.keyFrameCount];
    other.keyFrames[0].frame = 0;
    long long saved = 1; //sl slobodno mesto je 1
    for (int i = 0; i < loaded.frameCount; ++i) {
        if (needsKeyFrame(loaded.moves, i, other.policy, period)) {
            other.keyFrames[saved].frame = i + 1;
            ++saved;
        }
    }

    // 1. pretraga periodicnih snimaka (politika 0)
    std::cout << "Periodicno, T = " << period << '\n';
    if (loaded.policy == 0) {
        measureSearches(loaded, queries, seed);
    }
    else {
        measureSearches(other, queries, seed);
    }

    // 2. pretraga snimaka pri promeni akcije (politika 1)
    std::cout << "Pri promeni akcije\n";
    if (loaded.policy == 1) {
        measureSearches(loaded, queries, seed);
    }
    else {
        measureSearches(other, queries, seed);
    }

    delete[] other.keyFrames;
    return true;
}

int main() {
   
    char* actions = nullptr;
    int boardSize = 0;
    int frameCount = 0;
    long long gameSeed = 0;
    Replay loaded;
    while (true) {
        std::cout << "\n1. Odigraj partiju\n"
            << "2. Sacuvaj partiju\n"
            << "3. Ucitaj partiju\n"
            << "4. Pregledaj partiju\n"
            << "0. Izlaz\n"
            << "Izbor: ";
        int choice;
        if (!(std::cin >> choice)) {
            if (std::cin.eof() || std::cin.bad()) {
                break;
            }

            std::cerr << "Unesi broj opcije.\n";
            finishInputLine();
            continue;
        }

        finishInputLine();  // uklanja Enter posle broja opcije
        if (choice == 0) {
            break;
        }

        if (choice < 1 || choice > 4) {
            std::cerr << "Nepostojeca opcija.\n";
            continue;
        }

        if (choice == 2 && actions == nullptr) {
            std::cerr << "Prvo odigraj partiju.\n";
            continue;
        }

        if (choice == 4 && loaded.keyFrameCount == 0) {
            std::cerr << "Prvo ucitaj partiju.\n";
            continue;
        }

        std::cout << "1. Unos sa tastature\n"
            << "2. Unos iz tekstualne datoteke\n"
            << "Izbor: ";
        int source;
        if (!(std::cin >> source) || (source != 1 && source != 2)) {
            if (std::cin.eof() || std::cin.bad())
                break;
            std::cerr << "Unesi 1 ili 2.\n";
            finishInputLine();
            continue;
        }

        finishInputLine();
        try {
            std::ifstream inputFile;
            if (source == 2) { //iz fajla
                char fileName[256];
                std::cout << "Ime tekstualne datoteke: ";
                if (!readFileName(std::cin, fileName)) {
                    std::cerr << "Neispravno ime datoteke.\n";
                    if (std::cin.eof() || std::cin.bad())
                        break;
                    if (std::cin.fail())
                        finishInputLine();
                    continue;
                }//greska
                
               
                inputFile.open(fileName);
                if (!inputFile.is_open()) {
                    std::cerr << "Datoteka ne moze da se otvori.\n"; //greska
                    continue;
                }
            }

            std::istream& input = (source == 1)
                ? std::cin    // sa tastature
                : inputFile;  //iz fajla
            if (choice == 1) { //igranje
                actions = playGame(input, actions,
                    boardSize, frameCount, gameSeed);
            }

            else if (choice == 2) {
                saveGame(input, actions,
                    boardSize, frameCount, gameSeed); //cuvanje
            }

            else if (choice == 3) {
                loadGame(input, actions, frameCount, loaded); // loadovanje
            }

            else if (choice == 4) {
                if (reviewGame(input, loaded, actions)) {
                    boardSize = loaded.boardSize;
                    frameCount = loaded.frameCount;
                    gameSeed = loaded.gameSeed;
                }
            }
        }
        catch (...) {
            std::cerr << "Operacija nije uspela.\n";
        }

        if (std::cin.fail() && !std::cin.eof() && !std::cin.bad()) {
            finishInputLine();
        }
    }

    delete[] actions;
    delete[] loaded.moves;
    delete[] loaded.keyFrames;
    return 0;
}