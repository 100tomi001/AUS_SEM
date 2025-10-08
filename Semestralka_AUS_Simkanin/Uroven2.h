// Uroven2.h 
#pragma once

#define NOMINMAX
#include <windows.h>     // SetConsoleCP/OutputCP
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <limits>

#include <libds/amt/explicit_hierarchy.h>
#include <libds/amt/implicit_sequence.h>
#include <libds/adt/table.h>

#include "TypUzemia.h"
#include "ZaznamORoku.h"
#include "UzemnaJednotka.h"    // vrátane getOrCreateRok()
#include "Obec.h"
#include "Uroven4.h"           // sort_synovia
#include "Uroven3.h"           // vyhladajU3polaTypu
#include "Uroven1.h"           // safeStoi, convertUtf8ToCp1250

using ds::amt::MultiWayEH;
using ds::amt::MWEHBlock;
using ds::amt::IS;
using ds::adt::HashTable;

// pomôcky
inline bool isDigits(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), ::isdigit);
}

inline TypUzemia urciTyp(const std::string& kod) {
    if (kod == "AT")
        return TypUzemia::Rakusko;
    // Obec: päťciferné číslo
    if (kod.size() == 5 && isDigits(kod))
        return TypUzemia::Obec;
    // Región: AT + tri číslice
    if (kod.size() == 5 && kod.rfind("AT", 0) == 0)
        return TypUzemia::Region;
    // Geo: trojznakový (často dvoma písmenami + číslo), ale v tvojich dátach asi 3 znaky
    if (kod.size() == 3)
        return TypUzemia::Geo;
    // Republika: štyri znaky
    if (kod.size() == 4)
        return TypUzemia::Republika;
    // Fallback
    return TypUzemia::Region;
}
inline int typIndex(TypUzemia t) {
    switch (t) {
    case TypUzemia::Obec:      return 0;
    case TypUzemia::Region:    return 1;
    case TypUzemia::Republika: return 2;
    case TypUzemia::Geo:       return 3;
    case TypUzemia::Rakusko:   return 4;
    }
    return 0;
}


// -------------- načítanie názvov uzemí -------------------------------------
inline HashTable<std::string, std::string>
nacitajNazvyUzemnychJednotiek(const std::string& path) {
    HashTable<std::string, std::string> mapa;
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        auto s = convertUtf8ToCp1250(line);
        std::stringstream ss(s);
        std::string naz, kod;
        std::getline(ss, naz, ';');
        std::getline(ss, kod, ';');
        kod.erase(std::remove_if(kod.begin(), kod.end(),
            [](char c) { return c == '<' || c == '>' || std::isspace(c); }),
            kod.end());
        mapa.insert(kod, naz);
    }
    return mapa;
}

// -------------- načítanie zoznamu obcí (RawObecEntry) ----------------------
struct RawObecEntry { std::string nazov, kod, nadrKod; };
inline IS<RawObecEntry> nacitajObce(const std::string& path) {
    IS<RawObecEntry> L;
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        std::stringstream ss(line);
        RawObecEntry e;
        std::getline(ss, e.nazov, ';');
        std::getline(ss, e.kod, ';');
        std::getline(ss, e.nadrKod, ';');
        for (auto* p : { &e.kod, &e.nadrKod })
            p->erase(std::remove_if(p->begin(), p->end(),
                [](char c) { return c == '<' || c == '>' || std::isspace(c); }),
                p->end());
        L.insertLast().data_ = std::move(e);
    }
    return L;
}

// ---------------- Navigator pre pohyb v strome -----------------------------
class Navigator {
    MWEHBlock<UzemnaJednotka>* cur_;
    MultiWayEH<UzemnaJednotka>& tree_;
public:
    Navigator(MultiWayEH<UzemnaJednotka>& t)
        : cur_(t.accessRoot()), tree_(t) {}
    void goToChild(size_t i) {
        if (auto* c = tree_.accessSon(*cur_, i)) cur_ = c;
    }
    void goToParent() {
        if (!tree_.isRoot(*cur_))
            cur_ = tree_.accessParent(*cur_);
    }
    auto* current() const { return cur_; }
};

// ---------------- Trida UzemnaHierarchia (úroveň 2) ------------------------
class UzemnaHierarchia {
    MultiWayEH<UzemnaJednotka> strom_;
    HashTable<std::string, MWEHBlock<UzemnaJednotka>*> uzlyPerType_[5];


    // rekurzia pre kumuláciu dát
    void vypocitajKumulativneDataRek(MWEHBlock<UzemnaJednotka>* n) {
        if (!n) return;
        for (size_t i = 0; i < strom_.degree(*n); ++i)
            vypocitajKumulativneDataRek(strom_.accessSon(*n, i));
        for (size_t i = 0; i < strom_.degree(*n); ++i) {
            auto* c = strom_.accessSon(*n, i);
            for (size_t k = 0; k < c->data_.sizeRoky(); ++k) {
                const auto& r = c->data_.rokAt(k);
                auto& dst = n->data_.getOrCreateRok(r.rok);
                dst.muzi += r.muzi;
                dst.zeny += r.zeny;
            }
        }
    }

public:
    // 1) stavba hierarchie (územie.csv + obce.csv)
    MultiWayEH<UzemnaJednotka>& getStrom() { return strom_; }
    HashTable<std::string, MWEHBlock<UzemnaJednotka>*> uzlyPerType[5];

    void vytvorHierarchiu(const std::string& uzemieCsv,
        const std::string& obceCsv)
    {
        // 1.1 načítame mapu kód→názov
        auto nazvy = nacitajNazvyUzemnychJednotiek(uzemieCsv);

        // 1.2 vložíme koreň "AT"
        auto& root = strom_.emplaceRoot();
        root.data_.kod = "AT";
        root.data_.nazov = "Rakúsko";
        root.data_.typ = TypUzemia::Rakusko;
        uzlyPerType_[typIndex(TypUzemia::Rakusko)]
            .insert("AT", &root);

        // 1.3 zbierame všetky kódy okrem "AT" do IS<std::string>
        IS<std::string> keys;
        keys.reserveCapacity(nazvy.size());
        for (auto& ti : nazvy)
            if (ti.key_ != "AT")
                keys.insertLast().data_ = ti.key_;

        // 1.4 triedime podľa dĺžky + lexi
        ds::adt::QuickSort<std::string> sorter;
        sorter.sort(keys, [](auto const& A, auto const& B) {
            return A.size() < B.size()
                || (A.size() == B.size() && A < B);
            });

        // 1.5 vkladáme regiony/republiky/geo
        for (size_t i = 0; i < keys.size(); ++i) {
            auto const& kod = keys.access(i)->data_;
            std::string parentKod =
                kod.size() == 3 ? "AT"
                : kod.size() == 4 ? kod.substr(0, 3)
                : kod.substr(0, 4);

            int pIdx = typIndex(urciTyp(parentKod));
            if (!uzlyPerType_[pIdx].contains(parentKod)) continue;

            auto& parentBlk = *uzlyPerType_[pIdx].find(parentKod);
            auto& node = strom_.emplaceSon(parentBlk,
                parentBlk.sons_->size());
            node.data_.kod = kod;
            node.data_.nazov = nazvy.find(kod);
            node.data_.typ = urciTyp(kod);
            uzlyPerType_[typIndex(node.data_.typ)]
                .insert(kod, &node);
        }

        // 1.6 pridáme obce z obceCsv
        auto raw = nacitajObce(obceCsv);
        for (size_t i = 0; i < raw.size(); ++i) {
            auto& e = raw.access(i)->data_;
            int pIdx = typIndex(urciTyp(e.nadrKod));
            if (!uzlyPerType_[pIdx].contains(e.nadrKod)) continue;

            auto& parentBlk = *uzlyPerType_[pIdx].find(e.nadrKod);
            auto& node = strom_.emplaceSon(parentBlk,
                parentBlk.sons_->size());
            node.data_.kod = e.kod;
            node.data_.nazov = convertUtf8ToCp1250(e.nazov);
            node.data_.typ = TypUzemia::Obec;
            uzlyPerType_[typIndex(TypUzemia::Obec)]
                .insert(e.kod, &node);
        }
    }

    // 2) načítanie dát 2020..2024.csv
    void nacitajData(const std::string& csv, int rok) {
        std::ifstream f(csv);
        std::string line;
        // preskoč hlavičku
        for (int i = 0; i < 12 && std::getline(f, line); ++i);

        while (std::getline(f, line)) {
            auto s = convertUtf8ToCp1250(line);
            if (s.find("Nicht klassifizierbar") != std::string::npos)
                break;
            std::stringstream ss(s);
            std::string naz, kod, tmp, mu, sk, fe;
            std::getline(ss, naz, ';');
            std::getline(ss, kod, '>');
            std::getline(ss, tmp, ';');
            std::getline(ss, mu, ';');
            std::getline(ss, sk, ';');
            std::getline(ss, fe, ';');

            kod.erase(std::remove_if(kod.begin(), kod.end(),
                [](char c) { return c == '<' || std::isspace(c); }),
                kod.end());

            int m = safeStoi(mu), z = safeStoi(fe);
            TypUzemia ti = urciTyp(kod);
            int ix = typIndex(ti);
            if (!uzlyPerType_[ix].contains(kod)) continue;
            auto* blk = uzlyPerType_[ix].find(kod);
            blk->data_.pushRok({ rok, m, z });
        }
    }

    // 3) kumulatívna agregácia
    void vypocitajKumulativneData() {
        vypocitajKumulativneDataRek(strom_.accessRoot());
    }

    // 4) interaktívne prechádzanie

    void prechadzajHierarchiu() {
        Navigator nav(strom_);
        bool showData = false;

        while (true) {
            auto* cur = nav.current();
            // --- HLAVIČKA ---
            std::cout << "\n=== " << cur->data_.nazov
                << " [" << cur->data_.kod << "] ===\n";

            // --- ZBIERAME SYNOV ---
            size_t d = strom_.degree(*cur);
            IS<MWEHBlock<UzemnaJednotka>*> kids;
            kids.reserveCapacity(d);
            for (size_t i = 0; i < d; ++i) {
                auto* son = strom_.accessSon(*cur, i);
                if (son) {
                    auto& blk = kids.insertLast();
                    blk.data_ = son;
                }
            }

            // --- VYPÍŠEME SYNOV ---
            std::cout << "Synovia:\n";
            for (size_t i = 0; i < kids.size(); ++i) {
                auto* b = kids.access(i)->data_;
                std::cout << "  " << i << ": " << b->data_.nazov;
                if (showData && b->data_.sizeRoky() > 0) {
                    std::cout << "  | dáta:\n";
                    b->data_.vypis();
                }
                std::cout << "\n";
            }

            // --- PONUKA MOŽNOSTÍ ---
            std::cout << "-1: Späť \n  0.." << (kids.size() - 1)
                << ": dole \n"
                << "-2 : Koniec \n"
                << "-3 : Vyhľadaj medzi synmi  \n"
                << "-4 : Zobraz Data \n"
                << "-5 : Globálne vyhľadávanie \n"
                << "-6 : Zoradiť \n > ";

            int v; std::cin >> v;
            if (v == -2)       // koniec
                break;
            else if (v == -1)  // hore
                nav.goToParent();
            else if (v == -4)  // toggle dát
                showData = !showData;
            else if (v >= 0 && size_t(v) < kids.size())  // do syna
                nav.goToChild(v);

            else if (v == -3) {
                // Lokálny filter medzi aktuálnymi deťmi podľa rôznych kritérií
                std::cout << "\n=== Lokálny filter synov ===\n"
                    << "1) Podľa názvu\n"
                    << "2) Max. počet obyvateľov (≤ threshold)\n"
                    << "3) Min. počet obyvateľov (≥ threshold)\n"
                    << "0) Zrušiť\n"
                    << "Voľba: ";
                int mode; std::cin >> mode;
                if (mode == 0) break;

                std::string substr;
                int year = 0, threshold = 0;

                if (mode == 1) {
                    std::cout << "Zadaj substring (hľada sa v názve): ";
                    std::cin >> substr;
                    // pre pohodlie: lowercase
                    std::transform(substr.begin(), substr.end(), substr.begin(), ::tolower);
                }
                else if (mode == 2 || mode == 3) {
                    std::cout << "Zadaj rok: ";
                    std::cin >> year;
                    std::cout << (mode == 2
                        ? "Zadaj horný prah počtu obyvateľov: "
                        : "Zadaj dolný prah počtu obyvateľov: ");
                    std::cin >> threshold;
                }
                else {
                    std::cout << "Neplatná voľba režimu.\n";
                }

                std::cout << "\n=== Výsledky filteru ===\n";
                int found = 0;
                for (size_t i = 0; i < kids.size(); ++i) {
                    auto* blk = kids.access(i)->data_;
                    auto& U = blk->data_;
                    bool ok = false;

                    switch (mode) {
                    case 1: {
                        // case-insensitive hľadanie v U.nazov
                        std::string name = U.nazov;
                        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
                        ok = containsStr(name, substr);
                        continue;
                    }
                    case 2:
                        ok = hasMaxResidents(U.getTotal(year), threshold);
                        continue;
                    case 3:
                        ok = hasMinResidents(U.getTotal(year), threshold);
                        continue;
                    }

                    if (ok) {
                        std::cout << "  " << U.nazov
                            << " [" << U.kod << "]";
                        if (showData && U.sizeRoky() > 0) {
                            std::cout << "  | dáta:\n";
                            U.vypis();
                        }
                        std::cout << "\n";
                        ++found;
                    }
                }
                if (found == 0)
                    std::cout << "Žiadne zhodné jednotky.\n";

                std::cout << "Stlač Enter...";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
            }


            else if (v == -5) {
                // globálne vyhľadávanie cez vyhladajU3polaTypu
                std::cout << "Typ (obec,reg,republika,geo,rakusko): ";
                std::string ts; std::cin >> ts;
                TypUzemia ty;
                if (ts == "obec")      ty = TypUzemia::Obec;
                else if (ts == "reg")    ty = TypUzemia::Region;
                else if (ts == "republika") ty = TypUzemia::Republika;
                else if (ts == "geo")       ty = TypUzemia::Geo;
                else if (ts == "rakusko")   ty = TypUzemia::Rakusko;
                else { std::cout << "Neplatný typ\n"; continue; }

                std::cout << "Režim (1=názov,2=max,3=min): ";
                int mode; std::cin >> mode;
                std::string substr; int year = 0, thr = 0;
                if (mode == 1) {
                    std::cout << "Substring: "; std::cin >> substr;
                }
                else {
                    std::cout << "Rok: "; std::cin >> year;
                    std::cout << (mode == 2 ? "Max: " : "Min: ");
                    std::cin >> thr;
                }

                // získať hash‐tab pre daný typ
                int idx = typIndex(ty);
                vyhladajU3polaTypu(
                    uzlyPerType_[idx],
                    ty, substr,
                    mode, year, thr,
                    showData
                );

                std::cout << "Stlač Enter...";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
            }

            else if (v == -6) {
                // triedenie kids
                std::cout << "Zadaj rok: ";
                int yr; std::cin >> yr;
                std::cout << "Triediť (-1=abc,0=muži,1=ženy,2=spolu): ";
                int opt; std::cin >> opt;
                sort_synovia(kids, yr, opt);
                std::cout << "Stlač Enter...";
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cin.get();
            }
        }
    }
};