#pragma once

struct ZaznamORoku {
    int rok;
    int muzi;
    int zeny;

    bool operator==(const ZaznamORoku& other) const {
        return rok == other.rok &&
            muzi == other.muzi &&
            zeny == other.zeny;
    }
};
