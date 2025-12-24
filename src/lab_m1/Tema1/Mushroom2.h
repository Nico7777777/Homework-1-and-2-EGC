#pragma once

#ifndef GFXFRAMEWORK_BLOCURI_H
#define GFXFRAMEWORK_BLOCURI_H

#endif //GFXFRAMEWORK_BLOCURI_H
#include "Boilerplate2.h"

class Mushroom
{
public:
    /**
     * Obține instanța Singleton.
     * Parametrii sunt folosiți DOAR LA PRIMUL APEL.
     */
    static Mushroom& getInstance(CF leftBarWidth, CF resY, CF topBarHeight)
    {
        static Mushroom instance(leftBarWidth, resY, topBarHeight);
        return instance;
    }

    Mushroom(const Mushroom&) = delete;
    Mushroom& operator=(const Mushroom&) = delete;

    CV3 MUSHROOM_CAP_COLOR = glm::vec3(0.86f, 0.86f, 0.75f); // Bej deschis
    CV3 MUSHROOM_STEM_COLOR = glm::vec3(0.3f, 0.3f, 0.3f);  // Gri închis
    CV3 mushroomCorner;
    CF scale;

private:
    /**
     * Constructorul este PRIVAT și inițializează
     * toți membrii 'const'.
     */
    Mushroom(CF leftBarWidth, CF resY, CF topBarHeight) :
          mushroomCorner(CalculateCorner(leftBarWidth, resY, topBarHeight, topBarHeight * 0.8f)),
          scale(topBarHeight * 0.8f)
    {
        // Constructorul este acum gol
    }

    ~Mushroom() = default;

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