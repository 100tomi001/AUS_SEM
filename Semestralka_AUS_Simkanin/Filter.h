#pragma once
#include "Obec.h"
#include <libds/amt/implicit_sequence.h>

using ds::amt::IS;

template<typename T>
class UniversalFilter {
public:
    // 1) Pôvodný filter pre IS<T>
    template<typename Pred>
    static IS<T> filter(const IS<T>& in, Pred pred) {
        IS<T> out;
        out.reserveCapacity(in.size());
        for (size_t i = 0; i < in.size(); ++i) {
            const T& d = in.access(i)->data_;
            if (pred(d)) {
                auto& blk = out.insertLast();
                blk.data_ = d;
            }
        }
        return out;
    }

    template<typename Iter, typename Pred>
    static IS<T> filter(Iter begin, Iter end, Pred pred) {
        IS<T> out;
        for (auto it = begin; it != end; ++it) {
            if (pred(*it)) {
                auto& blk = out.insertLast();
                blk.data_ = *it;
            }
        }
        return out;
    }
};
