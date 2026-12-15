#pragma once
#include <iostream>
#include <fstream>

class Encoder {
private:
    //realizacija kodiranja pomocu dva niza
	int start[4096]; //poceci svakog koda
	int length[4096]; //pamti duzine svakog koda za koji cuvamo sifru

	int nextCode; //slobodno mesto
	int codeWidth;
	int resetCount; //broj ponistavanja
	long long compressedSize; 

	unsigned char currentByte;
	int bitCount;


	//trazi niz od size znakova koji pocinje na actions[positions]
	// odnosno proverava da li kod vec postoji u recniku
	//const, nece modifikovtati objekat nad kojim se poziva
	int findCode(const char* actions, int position, int size) const {
		for (int code = 257; code < nextCode; ++code) {
			if (length[code] != size)
				continue; //ne poklapaju se duzine

			int i = 0; //iterator
			while (i < size && actions[start[code] + i] == actions[position + i]) {
				++i;
			}

			if (i == size)
				return code;
		}
		return -1;
	}
	
    //dodaje bitove jednog koda u izlaz, od najznacajnijeg bita
    void writeCode(std::ofstream& file, int code) {
        for (int i = codeWidth - 1; i >= 0; --i) {
            int bit = (code >> i) & 1; // uzimam samo  bit na poziciji i
            currentByte = (currentByte << 1) | bit;//pomeraj udesno i dodavanje novog zdesna
            ++bitCount;

            if (bitCount == 8) { //zavrsen jedan bajt i upisuje se
                char byte = static_cast<char>(currentByte); //jer upis u fajl ocekuje char tip podataka
                file.write(&byte, 1); // 1 byte upisuje u datoteku
                ++compressedSize;

                currentByte = 0;
                bitCount = 0;
            }
        }
    }
public:

    //upisuje u binarnu datoteku
    bool encode(const char* actions, int frameCount, std::ofstream& file) {
        nextCode = 257; //prvi novi niz ce dobiti kod 257
        codeWidth = 9;
        resetCount = 0;
        compressedSize = 0;
        currentByte = 0;
        bitCount = 0;

        if (actions == nullptr || frameCount <= 0 || !file)
            return false; //nema akcija

        // prvi znak postaje STRING.
        int position = 0; //indeks na kom pocinje niz koji trenutno pamtim
        int currentLength = 1;
        int currentCode = static_cast<unsigned char>(actions[0]);

        //provera moze li da produzi trenutni niz
        for (int i = 1; i < frameCount; ++i) {
            // actions[i] je CHARACTER, a trazimo STRING + CHARACTER.
            int foundCode = findCode(actions, position, currentLength + 1);

            if (foundCode != -1) { // jeste u recniku
                currentCode = foundCode;
                ++currentLength;
            }
            else { //nije pronadjen kod
                // emitujemo STRING i dodajemo STRING + CHARACTER u recnik.
                writeCode(file, currentCode); 
                start[nextCode] = position;
                length[nextCode] = currentLength + 1;
                ++nextCode;

                if (nextCode == 4096) { //resetovanje recnika
                    writeCode(file, 256); //emituje se reset
                    ++resetCount;
                    nextCode = 257; //pocinje ispocetka
                    codeWidth = 9; //refreshuje se
                }
                else if (nextCode == (1 << codeWidth)) {
                    ++codeWidth; //sirina se povecava za jedan bit
                }

                // upravo procitani CHARACTER postaje sledeci STRING.
                position = i; // i je indeks sledeceg znaka kojim sam pokusala da produzim niz
                currentLength = 1;
                currentCode = static_cast<unsigned char>(actions[i]);

                if (!file)
                    return false;
            }
        }

        // poslednji STRING ostaje za upis nakon petlje.
        writeCode(file, currentCode);

        // nepotpun poslednji bajt dopunjavamo nulama sa desne strane.
        if (bitCount > 0) {
            currentByte = currentByte << (8 - bitCount);
            char byte = static_cast<char>(currentByte);
            file.write(&byte, 1);
            ++compressedSize;
        }

        return file.good();
    }

    long long getCompressedSize() const {
        return compressedSize;
    }

    int getResetCount() const {
        return resetCount;
    }

    void printDictionary(const char* actions, int firstCode, int lastCode) const {
        std::cout << "Recnik na kraju kompresije:\n";

        for (int code = firstCode; code <= lastCode; ++code) {
            std::cout << code << " -> ";

            if (code < 256) {
                std::cout << code;
            }
            else if (code == 256) {
                std::cout << "ponistavanje recnika";
            }
            else if (code >= nextCode) {
                std::cout << "nije dodeljen";
            }
            else {
                for (int i = 0; i < length[code]; ++i) {
                    unsigned char byte = actions[start[code] + i];
                    std::cout << static_cast<int>(byte) << ' ';
                }
            }

            std::cout << '\n';
        }
    }

};  
class Decoder {
private:
    int byte = 0;      // poslednji bajt procitan iz datoteke
    int bitsLeft = 0; // koliko bitova tog bajta jos treba procitati
    int start[4096]; //poceci svakog koda
    int length[4096];

    int readCode(std::ifstream& file, int width) { //cita 1 kod po pozivu
        int code = 0;

        for (int i = 0; i < width; ++i) {
            if (bitsLeft == 0) {
                byte = file.get();
                if (byte < 0) {
                    return -1;
                }
                bitsLeft = 8;
            }

            --bitsLeft;
            int bit = (byte >> bitsLeft) & 1;
            code = (code << 1) | bit;
        }

        return code;
    }

public:
    bool decode(std::ifstream& file, char moves[], int frameCount) {
        if (!file || moves == nullptr || frameCount <= 0) {
            return false;
        }

        int start[4096] = {};
        int length[4096] = {};
        int nextCode = 257;
        int width = 9;

        int written = 0;        // koliko akcija smo upisali u moves
        int previousStart = 0;  // gde pocinje prethodni dekodirani niz
        bitsLeft = 0;           // pocinjemo citanje nove partije

        while (written < frameCount) {
            if (written > 0) { //vec smo nesto upisali
                // novi unos je prethodni niz + prvi znak sledeceg niza.
                start[nextCode] = previousStart;
                length[nextCode] = written - previousStart + 1;
                ++nextCode;

                if (nextCode == 4096) {
                    if (readCode(file, width) != 256) {
                        return false;
                    }
                    nextCode = 257;
                    width = 9;
                }
                else if (nextCode == (1 << width)) {
                    ++width; //sirenje po potrebi
                }
            }

            int code = readCode(file, width);
            if (code < 0 || code == 256 || code >= nextCode) {
                return false;
            }
            //pamtimo pocetak trenutnog niza
            previousStart = written;

            if (code < 256) {
                // kod predstavlja jedan znak.
                moves[written] = static_cast<char>(code);
                ++written;
            }
            else {
                // kod predstavlja niz bajtova iz recnika.
                if (length[code] > frameCount - written) {
                    return false; // ne mogu da stanu znaci
                }

                for (int i = 0; i < length[code]; ++i) {
                    moves[written] = moves[start[code] + i];
                    ++written;
                }
            }
        }

        // preostali bitovi poslednjeg bajta moraju biti nule.
        int padding = byte & ((1 << bitsLeft) - 1);
        if (padding != 0) {
            return false;
        }

        // iz kompresovanih akcija treba da bude kraj datoteke.
        return file.get() < 0 && file.eof() && !file.bad();
    }
};