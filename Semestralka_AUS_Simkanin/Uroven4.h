#pragma once

#include <libds/amt/explicit_hierarchy.h>   // pre MultiWayEH a MWEHBlock
#include <libds/amt/implicit_sequence.h>    // pre IS<>
#include <libds/adt/table.h>                // ak používaš HashTable
#include <libds/adt/sorts.h> 
#include "UzemnaJednotka.h"                 // pre tvoj typ
#include "TypUzemia.h"                      // pre enum TypUzemia
// a ďalšie includes, ktoré potrebuješ…

using ds::amt::MWEHBlock;
using ds::amt::MultiWayEH;
using ds::amt::IS;
using ds::adt::HashTable;

// Kdekoľvek mimo funkcie:
inline void sort_synovia(
    IS<MWEHBlock<UzemnaJednotka>*>& synovia,
    int year,
    int option)
{
    ds::adt::QuickSort<MWEHBlock<UzemnaJednotka>*> sorter;

    switch (option) {
    case -1:
        sorter.sort(synovia,
            [](auto* A, auto* B) {
                return A->data_.nazov < B->data_.nazov;
            });
        std::cout << "[SORT] Abecedne podľa názvu\n";
        break;
    case  0:
        sorter.sort(synovia,
            [year](auto* A, auto* B) {
                return A->data_.getMuzi(year) < B->data_.getMuzi(year);
            });
        std::cout << "[SORT] Podľa mužov v roku " << year << "\n";
        break;
    case  1:
        sorter.sort(synovia,
            [year](auto* A, auto* B) {
                return A->data_.getZeny(year) < B->data_.getZeny(year);
            });
        std::cout << "[SORT] Podľa žien v roku " << year << "\n";
        break;
    case  2:
        sorter.sort(synovia,
            [year](auto* A, auto* B) {
                return (A->data_.getMuzi(year) + A->data_.getZeny(year))
                    < (B->data_.getMuzi(year) + B->data_.getZeny(year));
            });
        std::cout << "[SORT] Podľa spolu v roku " << year << "\n";
        break;
    default:
        std::cerr << "[ERROR] Neplatná možnosť triedenia: " << option << "\n";
        return;
    }

    // Vypíš nové poradie
    std::cout << "Zoradené synovia:\n";
    for (size_t i = 0; i < synovia.size(); ++i) {
        auto* blk = synovia.access(i)->data_;
        std::cout << "  " << i << ") "
            << blk->data_.nazov;
        if (option >= 0) {
            int v = (option == 0 ? blk->data_.getMuzi(year)
                : option == 1 ? blk->data_.getZeny(year)
                : blk->data_.getMuzi(year) + blk->data_.getZeny(year));
            std::cout << " – hodnota: " << v;
        }
        std::cout << "\n";
    }
    std::cout << "\n";
}
