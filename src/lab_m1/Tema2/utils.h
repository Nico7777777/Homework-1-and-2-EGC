#pragma once
#include "Tema2.h"
#include "lab_m1/Tema1/Boilerplate.h"

// namespace m1 {
//     class Tema2;
// }
using namespace m1;
const vector path = {
    // 0 -> Right; 1 -> Left; 2 -> Up; 3 -> Down
    1, 1, 1, 1, 1, 1, 1, 1, 1,
    3, 3, 3, 3, 3, 3, 3, 3, 0, 0, 0, 2, 0, 0, 0, 0, 0,
    0, 0, 0, 2, 2, 2, 2, 2, 2, 2, 2, 0, 0
    // 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2,
    // 0, 0, 0, 0, 0, 3, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0,
    // 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0,
    // 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2,
    // 2, 2, 2, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3,
    // 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2,
    // 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1,
    // 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1,
    // 1, 1, 1, 1, 1, 3, 3, 1, 1, 1, 2, 2, 2, 2, 2, 2
};
inline bool munte1(CI x, CI y) {
    return 2 < x && x <= 6 && y > 15 && y <= 20;
}
inline bool munte2(CI x, CI y) {
    return x > 11 && x <= 17 && 9 < y && y <= 12;
}
inline bool munte3(CI x, CI y) {
    return (x > 25 && 10 < y && y <= 13)
    || (x > 27 && x < 39 && 13 < y && y <= 14);
}
inline bool river(CI x, CI y) {
    return (x < 12 && (y == 2 || y == 3))
        || ((x == 12 || x == 13) && 2 <= y && y < 5)
        || ((y == 5 || y == 4) && 12 <= x && x < Tema2::plateau_width);
}
inline bool stream1(CI x, CI y) {
    return (x == 20 || x == 21) && 5 <= y && y < Tema2::plateau_length;
}
inline bool stream2(CI x, CI y) {
    return ((x == 29 || x == 30) && 5 <= y && y < 19)
            || ((y == 17 || y == 18) && 30 <= x && x < 33)
            || ((x == 33 || x == 34) && 17 <= y && y < Tema2::plateau_length);
}