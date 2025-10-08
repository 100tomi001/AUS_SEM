#pragma once

#include "UzemnaJednotka.h"
#include "Uroven1.h"                   // containsStr, hasMaxResidents, hasMinResidents, safeStoi
#include <libds/amt/implicit_sequence.h>
#include "Uroven4.h"          // sort_synovia
#include <libds/adt/table.h>
#include <libds/amt/explicit_hierarchy.h>
#include <iostream>
#include <algorithm>
#include <string>

using ds::amt::IS;
using ds::amt::MWEHBlock;
using ds::adt::TableItem;
using ds::adt::HashTable;

inline void vyhladajU3polaTypu(
    HashTable<std::string, MWEHBlock<UzemnaJednotka>*>& uzly,
    TypUzemia typ,
    const std::string& substr,
    int mode = 1,
    int year = 0,
    int threshold = 0,
    bool showData = false                 // nový parameter
) {
    // 1) zhromaždíme vhodné bloky do ImplicitSequence
    IS<MWEHBlock<UzemnaJednotka>*> vysledky;
    size_t visited = 0, limit = uzly.size();
    for (auto& item : uzly) {
        if (visited++ >= limit) break;
        auto* block = item.data_;
        if (!block || block->data_.typ != typ) continue;

        auto& U = block->data_;
        bool ok = false;
        switch (mode) {
        case 1: {
            // filter pod¾a názvu (case-insensitive)
            std::string s = substr;
            std::transform(s.begin(), s.end(), s.begin(), ::tolower);
            std::string nl = U.nazov;
            std::transform(nl.begin(), nl.end(), nl.begin(), ::tolower);
            ok = containsStr(nl, s);
            break;
        }
        case 2:
            ok = hasMaxResidents(U.getTotal(year), threshold);
            break;
        case 3:
            ok = hasMinResidents(U.getTotal(year), threshold);
            break;
        }
        if (ok) {
            auto& blk2 = vysledky.insertLast();
            blk2.data_ = block;
        }
    }

    // 2) žiadne výsledky?
    if (vysledky.size() == 0) {
        std::cout << "Nenašla sa žiadna jednotka.\n";
        return;
    }

    // 3) predbežný výpis
    std::cout << "=== Nájde výsledky (" << vysledky.size() << ") ===\n";
    for (size_t i = 0; i < vysledky.size(); ++i) {
        auto* b = vysledky.access(i)->data_;
        std::cout << "  " << i << ") "
            << b->data_.nazov
            << " [" << b->data_.kod << "]";
        if (showData && b->data_.sizeRoky() > 0) {
            std::cout << "  | Dáta:\n";
            b->data_.vypis();
        }
        std::cout << "\n";
    }

    // 4) ponuka triedenia
    std::cout << "Chceš zoradi tieto výsledky? (y/n): ";
    char c; std::cin >> c;
    if (c == 'y' || c == 'Y') {
        int opt;
        std::cout << "Zadaj možnos triedenia (-1: abc, 0: muži, 1: ženy, 2: spolu): ";
        std::cin >> opt;
        if (opt != -1) {
            std::cout << "Zadaj rok";
            std::cin >> year;
        }
        sort_synovia(vysledky, year, opt);

        std::cout << "--- Zoradené výsledky ---\n";
        for (size_t i = 0; i < vysledky.size(); ++i) {
            auto* b = vysledky.access(i)->data_;
            std::cout << "  " << i << ") "
                << b->data_.nazov
                << " [" << b->data_.kod << "]";
            if (showData && b->data_.sizeRoky() > 0) {
                std::cout << "  | Dáta:\n";
                b->data_.vypis();
            }
            std::cout << "\n";
        }
    }
}
