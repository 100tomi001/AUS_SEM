#pragma once
#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <codecvt>
#include <locale>
#include <algorithm>
#include "Obec.h" // Tu je definícia Obec a ZaznamORoku

class LoadFile {
public:
    static void nacitajZoSuboru(const std::string& filename, int rok, std::vector<Obec>& obce) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Nepodarilo sa otvori súbor: " << filename << '\n';
            return;
        }

        std::string line;
        for (int i = 0; i < 12 && std::getline(file, line); ++i);  // preskoè hlavièku

        std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;

        while (std::getline(file, line)) {
            std::wstring wide_line = converter.from_bytes(line);
            std::string converted_line(wide_line.begin(), wide_line.end());

            if (converted_line.find("Nicht klassifizierbar") != std::string::npos) {
                break;
            }

            std::stringstream ss(converted_line);
            std::string nazov, kod, muziStr, skip1, zenyStr;

            std::getline(ss, nazov, ';');
            std::getline(ss, kod, '>');
            std::string temp;
            std::getline(ss, temp, ';');
            std::getline(ss, muziStr, ';');
            std::getline(ss, skip1, ';');
            std::getline(ss, zenyStr, ';');

            int muzi = std::stoi(muziStr);
            int zeny = safeStoi(zenyStr);
            kod.erase(std::remove(kod.begin(), kod.end(), '<'), kod.end());

            auto it = std::find_if(obce.begin(), obce.end(), [&](const Obec& o) {
                return o.kod == kod;
                });

            if (it != obce.end()) {
                it->roky.push_back({ rok, muzi, zeny });
            }
            else {
                Obec nova;
                nova.nazov = nazov;
                nova.kod = kod;
                nova.roky.push_back({ rok, muzi, zeny });
                obce.push_back(nova);
            }
        }

        file.close();
    }

private:
    static int safeStoi(const std::string& str) {
        try {
            return std::stoi(str);
        }
        catch (...) {
            return 0;
        }
    }
};
