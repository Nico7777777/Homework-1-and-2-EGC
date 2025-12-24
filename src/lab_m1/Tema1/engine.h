#pragma once

#ifndef GFXFRAMEWORK_BLOCURI_H
#define GFXFRAMEWORK_BLOCURI_H
#include "lab_m1/Tema1/Boilerplate.h"

#endif //GFXFRAMEWORK_BLOCURI_H
#include "Boilerplate.h"

class engine2
{
public:
    /**
     * Obține instanța Singleton.
     * Parametrii sunt folosiți DOAR LA PRIMUL APEL.
     */
    static engine2& getInstance(CF slotHeight, CF topBlueBorderY, CF leftBarWidth)
    {
        static engine2 instance(slotHeight, topBlueBorderY, leftBarWidth);
        return instance;
    }

    engine2(const engine2&) = delete;
    engine2& operator=(const engine2&) = delete;

    CV3 BLOCK_COLOR = glm::vec3(1.0f, 0.65f, 0.0f); // Portocaliu deschis
    CV3 FLAME_COLOR = glm::vec3(1.0f, 0.4f, 0.0f);  // Portocaliu închis
    CF slotCenterX, slot2_CenterY;
    CV3 engineCorner;
    CF scale;

private:
    /**
     * Constructorul este PRIVAT și inițializează
     * toți membrii 'const'.
     */
    engine2(CF slotHeight, CF topBlueBorderY, CF leftBarWidth) :
        slotCenterX(leftBarWidth / 2.0f),
        slot2_CenterY(topBlueBorderY - slotHeight - slotHeight / 2.0f),
        // engineCorner(doCorner(slotCenterX, slot2_CenterY + (slotHeight * 0.1f) / 2.0f, 0)), // Inițializează scale întâi
        engineCorner(doCorner(slotCenterX - slotHeight * 0.2f, slot2_CenterY - slotHeight * 0.2f, 0)),
        scale(slotHeight * 0.4f) // Acum 'scale' e valid
        {
        }

    ~engine2() = default;

    /**
     * Funcție helper statică privată pentru a păstra logica
     * de calcul a colțului într-un singur loc.
     */
    static glm::vec3 doCorner(CF slotX, CF slotY, CF scale) {
        return {slotX, slotY, 0};
    }
};