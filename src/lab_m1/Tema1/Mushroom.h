#pragma once

#ifndef GFXFRAMEWORK_BLOCURI_H
#define GFXFRAMEWORK_BLOCURI_H
#include "lab_m1/Tema1/Boilerplate.h"

#endif //GFXFRAMEWORK_BLOCURI_H
#include "Boilerplate.h"

class Mushroom2
{
public:
    /**
     * Obține instanța Singleton.
     * Parametrii sunt folosiți DOAR LA PRIMUL APEL.
     */
    static Mushroom2& getInstance(CF leftBarWidth, CF resY, CF topBarHeight)
    {
        static Mushroom2 instance(leftBarWidth, resY, topBarHeight);
        return instance;
    }

    Mushroom2(const Mushroom2&) = delete;
    Mushroom2& operator=(const Mushroom2&) = delete;

    CV3 MUSHROOM_CAP_COLOR = glm::vec3(0.86f, 0.86f, 0.75f); // Bej deschis
    CV3 MUSHROOM_STEM_COLOR = glm::vec3(0.3f, 0.3f, 0.3f);  // Gri închis
    CV3 mushroomCorner;
    CF scale;

private:
    /**
     * Constructorul este PRIVAT și inițializează
     * toți membrii 'const'.
     */
    Mushroom2(CF leftBarWidth, CF resY, CF topBarHeight) :
          mushroomCorner(CalculateCorner(leftBarWidth, resY, topBarHeight, topBarHeight * 0.8f)),
          scale(topBarHeight * 0.8f)
    {
        // Constructorul este acum gol
    }

    ~Mushroom2() = default;

    /**
     * Funcție helper statică privată pentru a păstra logica
     * de calcul a colțului într-un singur loc.
     */
    static glm::vec3 CalculateCorner(CF leftBarWidth, CF resY, CF topBarHeight, CF scale_)
    {
        CF boxCenterX = leftBarWidth / 2.0f;
        CF boxCenterY = i_to_f(resY) - topBarHeight / 2.0f;

        return glm::vec3(
            boxCenterX - scale_ / 2.0f + 20.0f,
            boxCenterY - scale_ / 2.0f - 15.0f,
            0
        );
    }
};