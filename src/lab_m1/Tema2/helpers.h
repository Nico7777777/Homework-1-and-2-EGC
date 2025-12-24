//
// Created by nick on 12/21/25.
//

#ifndef GFXFRAMEWORK_HELPERS_H
#define GFXFRAMEWORK_HELPERS_H

#endif //GFXFRAMEWORK_HELPERS_H
#include "Tema2.h"

namespace m1 {
    inline bool munte1(CI x, CI y) {
        return 2 < x && x <= 6 && y > 15 && y <= 20;
    }
    inline bool munte2(CI x, CI y) {
        return x > 11 && x <= 17 && 9 < y && y <= 12;
    }
    inline bool munte3(CI x, CI y) {
        return x > 25 && 10 < y && y <= 12;
    }
    inline bool river(CI x, CI y, const Tema2 *t) {
        return (x < 12 && (y == 2 || y == 3))
            || ((x == 12 || x == 13) && 2 <= y && y < 5)
            || ((y == 5 || y == 4) && 12 <= x && x < t->getMapWidth());
    }
    inline bool stream1(CI x, CI y, const Tema2 *t) {
        return x == 20 && 5 <= y && y < t->getMapHeight();
    }
    inline bool stream2(CI x, CI y, const Tema2 *t) {
        return (x == 30 && 5 <= y && y < 17)
                || (y == 17 && 30 <= x && x < 33)
                || (x == 33 && 17 <= y && y < t->getMapHeight());
    }
}