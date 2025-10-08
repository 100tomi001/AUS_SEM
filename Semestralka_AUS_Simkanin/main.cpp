/*#include <iostream>
#include "UzemnaJednotka.h"
#include "Uroven1.h"
#include "Uroven2.h"
#include "Uroven3.h"
#include <libds/amt/explicit_hierarchy.h>





using namespace ds::amt;

int main() {
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);
    //_CRTDBG_CHECK_EVERY_16_DF;
    SetConsoleOutputCP(1250);
    SetConsoleCP(1250);
    //int* a = new int(10);
    //int* b = new int(10);
    MultiWayEH<UzemnaJednotka> strom;

    auto nazvy = nacitajNazvyUzemnychJednotiek("Data/uzemie.csv");

    vytvorHierarchiu(strom, nazvy);

    // 4) Naèítame obyvate¾ské dáta z piatich CSV
    nacitajData("Data/2020.csv", 2020, strom);
    nacitajData("Data/2021.csv", 2021, strom);
    nacitajData("Data/2022.csv", 2022, strom);
    nacitajData("Data/2023.csv", 2023, strom);
    nacitajData("Data/2024.csv", 2024, strom);

    // 5) Urobíme kumulatívnu agregáciu dát smerom hore po hierarchy
    vypocitajKumulativneData(strom);

    // 6) Spustíme interaktívny prehliadaè
    prechadzajHierarchiu(strom);

    prechadzajHierarchiu(strom);

    return 0;
}*/

#include <iostream>
#include <windows.h>                    // SetConsoleCP / SetConsoleOutputCP
#include <libds/amt/explicit_hierarchy.h>

#include "TypUzemia.h"
#include "ZaznamORoku.h"
#include "UzemnaJednotka.h"
#include "Uroven1.h"                    // safeStoi, convertUtf8ToCp1250, containsStr...
#include "Uroven2.h"                    // tu je trieda UzemnaHierarchia
#include "Uroven3.h"                    // vyhladajU3polaTypu
#include "Uroven4.h"                    // sort_synovia


int main() {
    // zapneme leak-check pri ukonèení
    _CrtSetDbgFlag(_CRTDBG_ALLOC_MEM_DF | _CRTDBG_LEAK_CHECK_DF);

    // korektné zobrazenie diakritiky
    SetConsoleOutputCP(1250);
    SetConsoleCP(1250);

    // 1) vytvoríme inštanciu hierarchie
    UzemnaHierarchia UH;

    // 2) zostavíme strom: najprv uzemie.csv, potom obce.csv
    UH.vytvorHierarchiu("Data/uzemie.csv", "Data/obce.csv");

    // 3) naèítame dáta z piatich rokov
    UH.nacitajData("Data/2020.csv", 2020);
    UH.nacitajData("Data/2021.csv", 2021);
    UH.nacitajData("Data/2022.csv", 2022);
    UH.nacitajData("Data/2023.csv", 2023);
    UH.nacitajData("Data/2024.csv", 2024);

    // 4) kumulatívna agregácia
    UH.vypocitajKumulativneData();

    // 5) spustíme interaktívne prechádzanie
    UH.prechadzajHierarchiu();

    return 0;
}

