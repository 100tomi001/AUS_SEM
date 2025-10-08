#pragma once
#define NOMINMAX
#include <windows.h>
#undef max
#undef min

#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <string>
#include <functional>
#include "Obec.h"
#include "Filter.h"
#include <libds/amt/implicit_sequence.h> 

using ds::amt::IS;


//————————————————————————————————————————————————————————————————————————————
// UTF-8 <-> CP-1250 konverzie
//————————————————————————————————————————————————————————————————————————————
inline std::wstring MultiByteToWide(const std::string& input) {
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.length(), NULL, 0);
    std::wstring result(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, input.c_str(), (int)input.length(), &result[0], size_needed);
    return result;
}

inline std::string WideToMultiByte(const std::wstring& input) {
    int size_needed = WideCharToMultiByte(CP_ACP, 0, input.c_str(), (int)input.length(), NULL, 0, NULL, NULL);
    std::string result(size_needed, 0);
    WideCharToMultiByte(CP_ACP, 0, input.c_str(), (int)input.length(), &result[0], size_needed, NULL, NULL);
    return result;
}

inline std::string convertUtf8ToCp1250(const std::string& utf8Str) {
    int wideLen = MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), -1, nullptr, 0);
    if (wideLen == 0) return "";
    std::wstring wideStr(wideLen, 0);
    MultiByteToWideChar(CP_UTF8, 0, utf8Str.c_str(), -1, &wideStr[0], wideLen);
    int ansiLen = WideCharToMultiByte(1250, 0, wideStr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (ansiLen == 0) return "";
    std::string result(ansiLen, 0);
    WideCharToMultiByte(1250, 0, wideStr.c_str(), -1, &result[0], ansiLen, nullptr, nullptr);
    return result;
}

//————————————————————————————————————————————————————————————————————————————
// Lambda-predikáty
//————————————————————————————————————————————————————————————————————————————
inline std::function<bool(const std::string&, const std::string&)> containsStr =
[](const std::string& str, const std::string& substr) {
    return str.find(substr) != std::string::npos;
    };

inline std::function<bool(int, int)> hasMaxResidents =
[](int pocet, int max) {
    return pocet <= max;
    };

inline std::function<bool(int, int)> hasMinResidents =
[](int pocet, int min) {
    return pocet >= min;
    };

//————————————————————————————————————————————————————————————————————————————
// Bezpečné stoi
//————————————————————————————————————————————————————————————————————————————
inline int safeStoi(const std::string& str) {
    try { return std::stoi(str); }
    catch (...) { return 0; }
}

//————————————————————————————————————————————————————————————————————————————
// Rozklad riadku na tokeny
//————————————————————————————————————————————————————————————————————————————
inline IS<std::string> split(const std::string& line, char delim = ';') {
    IS<std::string> tokens;
    std::stringstream ss(line);
    std::string tok;
    while (std::getline(ss, tok, delim)) {
        auto& blk = tokens.insertLast();
        blk.data_ = tok;
    }
    return tokens;
}

//————————————————————————————————————————————————————————————————————————————
// Univerzálny filter (pár iterátorov by sa tu tiež dal podporiť)
//————————————————————————————————————————————————————————————————————————————
// 1) Wrapper pre IS<T> verziu
template<typename T, typename Pred>
inline IS<T> filter(const IS<T>& in, Pred pred) {
    return UniversalFilter<T>::filter(in, pred);
}

// 2) Wrapper pre pair<iterátory> verziu
template<typename Iter, typename Pred>
inline IS<typename std::iterator_traits<Iter>::value_type>
filter(Iter begin, Iter end, Pred pred) {
    using T = typename std::iterator_traits<Iter>::value_type;
    return UniversalFilter<T>::filter(begin, end, pred);
}

//————————————————————————————————————————————————————————————————————————————
// Načítanie CSV do IS<Obec>
//————————————————————————————————————————————————————————————————————————————
inline void nacitajZoSuboru(
    const std::string& filename,
    int rok,
    IS<Obec>& obce)
{
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Nepodarilo sa otvoriť súbor: " << filename << '\n';
        return;
    }
    // preskočiť hlavičku
    std::string line;
    for (int i = 0; i < 12 && std::getline(file, line); ++i);

    while (std::getline(file, line)) {
        std::string conv = convertUtf8ToCp1250(line);
        if (conv.find("Nicht klassifizierbar") != std::string::npos)
            break;

        auto tokens = split(conv, ';');
        if (tokens.size() < 5) continue;
        std::string nazov = tokens.access(0)->data_;
        std::string kodTemp = tokens.access(1)->data_;
        std::string muziStr = tokens.access(3)->data_;
        std::string zenyStr = tokens.access(5)->data_;

        // čistý kód
        kodTemp.erase(std::remove(kodTemp.begin(), kodTemp.end(), '<'), kodTemp.end());
        kodTemp.erase(std::remove_if(kodTemp.begin(), kodTemp.end(),
            [](unsigned char c) { return std::isspace(c); }), kodTemp.end());

        int muzi = safeStoi(muziStr);
        int zeny = safeStoi(zenyStr);

        // vložiť alebo doplniť
        bool found = false;
        for (size_t i = 0; i < obce.size(); ++i) {
            Obec& e = obce.access(i)->data_;
            if (e.kod == kodTemp) {
                e.pushRok({ rok, muzi, zeny });
                found = true;
                break;
            }
        }
        if (!found) {
            Obec nova;
            nova.nazov = nazov;
            nova.kod = kodTemp;
            nova.reserveRoky(1);
            nova.pushRok({ rok, muzi, zeny });
            auto& blk = obce.insertLast();
            blk.data_ = std::move(nova);
        }
    }
    file.close();
    std::cout << "Načítané: " << filename << "\n";
}

//————————————————————————————————————————————————————————————————————————————
// Výpis IS<Obec>
//————————————————————————————————————————————————————————————————————————————
inline void vypisObce(const IS<Obec>& obce) {
    SetConsoleOutputCP(1250);
    SetConsoleCP(1250);
    for (size_t i = 0; i < obce.size(); ++i) {
        const Obec& o = obce.access(i)->data_;
        std::cout << "Obec: " << o.nazov << " (kód: " << o.kod << ")\n";
        for (size_t j = 0; j < o.sizeRoky(); ++j) {
            const auto& z = o.rokAt(j);
            std::cout << "  Rok " << z.rok
                << ": muži=" << z.muzi
                << ", ženy=" << z.zeny
                << ", spolu=" << (z.muzi + z.zeny)
                << "\n";
        }
        std::cout << "--------------------------------------------------\n";
    }
}

//————————————————————————————————————————————————————————————————————————————
// Lokálne filtrovanie vetvy (užíva IS a filter)
//————————————————————————————————————————————————————————————————————————————
inline void main_U_vetva(const IS<Obec>& obceVetvy) {
    IS<Obec> obce(obceVetvy);
    SetConsoleOutputCP(1250);
    SetConsoleCP(1250);

    while (true) {
        std::cout << "\n=== Lokálne filtrovanie obcí v aktuálnej vetve ===\n"
            << "1 - názov obsahuje reťazec\n"
            << "2 - max počet obyvateľov v danom roku\n"
            << "3 - min počet obyvateľov v danom roku\n"
            << "0 - späť do hierarchie\n"
            << "Voľba: ";
        int volba; std::cin >> volba;
        if (volba == 0) break;

        if (volba == 1) {
            std::string s; std::cout << "Zadaj reťazec: "; std::cin >> s;
            auto pred = [&](Obec const& o) { return o.nazov.find(s) != std::string::npos; };
            auto res = filter(obce, pred);
            vypisObce(res);
        }
        else if (volba == 2 || volba == 3) {
            int rok, p;
            std::cout << "Zadaj rok: "; std::cin >> rok;
            std::cout << (volba == 2 ? "Max: " : "Min: ");
            std::cin >> p;

            if (volba == 2) {
                auto predMax = [rok, p](Obec const& o) {
                    return o.getCelkovo(rok) <= p;
                    };
                auto res = filter(obce, predMax);
                vypisObce(res);
            }
            else {
                auto predMin = [rok, p](Obec const& o) {
                    return o.getCelkovo(rok) >= p;
                    };
                auto res = filter(obce, predMin);
                vypisObce(res);
            }
        }

        else {
            std::cout << "Neplatná voľba\n";
        }
    }
}
