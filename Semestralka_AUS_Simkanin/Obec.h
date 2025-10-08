#pragma once

#include <string>
#include <iostream>
#include <cstring>    // pre std::memcpy
#include "TypUzemia.h"
#include "ZaznamORoku.h"

struct Obec {
    std::string nazov;
    std::string kod;
    TypUzemia typ = TypUzemia::Obec;

    // --- vlastné pole rokov ---
    ZaznamORoku* roky = nullptr; // ukazovate¾ na buffer
    size_t      rokCount = 0;        // aktuálny poèet
    size_t      rokCap = 0;        // kapacita bufferu

    ~Obec() {
        delete[] roky;
    }

    // zabezpeèí, aby kapacita bola aspoò 'newCap'
    void reserveRoky(size_t newCap) {
        if (newCap <= rokCap) return;
        ZaznamORoku* buf = new ZaznamORoku[newCap];
        if (roky) {
            std::memcpy(buf, roky, rokCount * sizeof(ZaznamORoku));
            delete[] roky;
        }
        roky = buf;
        rokCap = newCap;
    }

    // pridá nový záznam na koniec
    void pushRok(const ZaznamORoku& z) {
        if (rokCount == rokCap) {
            // dvojitá stratégia (alebo aspoò 4)
            reserveRoky(rokCap ? rokCap * 2 : 4);
        }
        roky[rokCount++] = z;
    }

    // poèet záznamov
    size_t sizeRoky() const { return rokCount; }

    // indexový prístup
    const ZaznamORoku& rokAt(size_t i) const { return roky[i]; }
    ZaznamORoku& rokAt(size_t i) { return roky[i]; }

    // ----------------------------------

    int getCelkovo(int rok) const {
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == rok) return roky[i].muzi + roky[i].zeny;
        }
        return 0;
    }

    int getMuzi(int rok) const {
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == rok) return roky[i].muzi;
        }
        return 0;
    }

    int getZeny(int rok) const {
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == rok) return roky[i].zeny;
        }
        return 0;
    }

    void vypis() const {
        std::cout << "Obec: " << nazov << " (kód: " << kod << ")\n";
        for (size_t i = 0; i < rokCount; ++i) {
            auto const& z = roky[i];
            std::cout << "  Rok " << z.rok
                << ": muži = " << z.muzi
                << ", ženy = " << z.zeny
                << ", spolu = " << (z.muzi + z.zeny)
                << "\n";
        }
    }
};
