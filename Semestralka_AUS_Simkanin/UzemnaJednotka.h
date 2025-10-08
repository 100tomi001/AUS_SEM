#pragma once

#include <string>
#include <iostream>
#include <cstring>    // pre std::memcpy
#include "TypUzemia.h"
#include "ZaznamORoku.h"
#include "Obec.h"

struct UzemnaJednotka {
    std::string nazov;
    std::string kod;
    TypUzemia typ = TypUzemia::Obec;

    // vlastné dynamické pole pre roky
    ZaznamORoku* roky = nullptr;
    size_t      rokCount = 0;
    size_t      rokCap = 0;

    UzemnaJednotka() = default;
    ~UzemnaJednotka() { delete[] roky; }

    // konštruktor z Obec – kopíruje všetky roky
    UzemnaJednotka(const Obec& o)
        : nazov(o.nazov)
        , kod(o.kod)
        , typ(o.typ)
    {
        reserveRoky(o.sizeRoky());
        for (size_t i = 0; i < o.sizeRoky(); ++i) {
            roky[rokCount++] = o.rokAt(i);
        }
    }

    // zväèší kapacitu na aspoò newCap
    void reserveRoky(size_t newCap) {
        if (newCap <= rokCap) return;
        size_t finalCap = rokCap ? rokCap * 2 : 4;
        if (finalCap < newCap) finalCap = newCap;
        ZaznamORoku* buf = new ZaznamORoku[finalCap];
        if (roky) {
            std::memcpy(buf, roky, rokCount * sizeof(ZaznamORoku));
            delete[] roky;
        }
        roky = buf;
        rokCap = finalCap;
    }

    // pridá nový záznam na koniec
    void pushRok(const ZaznamORoku& z) {
        if (rokCount == rokCap) reserveRoky(rokCount + 1);
        roky[rokCount++] = z;
    }

    // ve¾kos a prístup
    size_t sizeRoky() const { return rokCount; }
    const ZaznamORoku& rokAt(size_t idx) const { return roky[idx]; }
    ZaznamORoku& rokAt(size_t idx) { return roky[idx]; }

    // ** nové metódy pod¾a roku **
    int getMuzi(int targetYear) const {
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == targetYear)
                return roky[i].muzi;
        }
        return 0;
    }

    int getZeny(int targetYear) const {
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == targetYear)
                return roky[i].zeny;
        }
        return 0;
    }

    int getTotal(int targetYear) const {
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == targetYear)
                return roky[i].muzi + roky[i].zeny;
        }
        return 0;
    }

    // agregaèné cez všetky roky (bez zadávania roku)
    int getMuzi() const {
        int sum = 0;
        for (size_t i = 0; i < rokCount; ++i)
            sum += roky[i].muzi;
        return sum;
    }
    int getZeny() const {
        int sum = 0;
        for (size_t i = 0; i < rokCount; ++i)
            sum += roky[i].zeny;
        return sum;
    }
    int getCelkovo() const {
        return getMuzi() + getZeny();
    }

    // debug-výpis
    void vypis() const {
        std::cout << "Jednotka: " << nazov
            << " (" << kod << "), typ = ";
        switch (typ) {
        case TypUzemia::Rakusko:  std::cout << "Rakúsko";   break;
        case TypUzemia::Geo:       std::cout << "Geo";        break;
        case TypUzemia::Republika: std::cout << "Republika";  break;
        case TypUzemia::Region:    std::cout << "Región";     break;
        case TypUzemia::Obec:      std::cout << "Obec";       break;
        }
        std::cout << "\n";
        for (size_t i = 0; i < rokCount; ++i) {
            const auto& z = roky[i];
            std::cout << "  Rok " << z.rok
                << ": muži=" << z.muzi
                << ", ženy=" << z.zeny
                << ", spolu=" << (z.muzi + z.zeny)
                << "\n";
        }
    }

    bool operator==(const UzemnaJednotka& o) const {
        if (nazov != o.nazov || kod != o.kod || typ != o.typ) return false;
        if (rokCount != o.rokCount) return false;
        for (size_t i = 0; i < rokCount; ++i)
            if (!(roky[i] == o.roky[i])) return false;
        return true;
    }

    ZaznamORoku& getOrCreateRok(int targetYear) {
        // najprv skúsime nájs už existujúci záznam
        for (size_t i = 0; i < rokCount; ++i) {
            if (roky[i].rok == targetYear)
                return roky[i];
        }
        // neexistuje – vytvoríme nový záznam na konci
        reserveRoky(rokCount + 1);
        roky[rokCount] = ZaznamORoku{ targetYear, 0, 0 };
        return roky[rokCount++];
    }
};
