#pragma once

#ifndef GFXFRAMEWORK_BLOCURI_H
#define GFXFRAMEWORK_BLOCURI_H
#include "lab_m1/Tema1/Boilerplate.h"

#endif //GFXFRAMEWORK_BLOCURI_H
#include "Boilerplate.h"

class Cannon2
{
public:
    /**
     * Obține instanța Singleton.
     * Parametrii sunt folosiți DOAR LA PRIMUL APEL.
     */
    static Cannon2& getInstance(CF topBlueBorderY, CF slotHeight, CF leftBarWidth)
    {
        static Cannon2 instance(topBlueBorderY, slotHeight, leftBarWidth);
        return instance;
    }

    Cannon2(const Cannon2&) = delete;
    Cannon2& operator=(const Cannon2&) = delete;

    // --- MEMBRII PUBLICI (fără get/set) ---
    // Aceștia sunt 'const' (read-only) și pot fi
    // accesați direct.
    CV3 CANNON_BASE_COLOR = glm::vec3(0.3f, 0.3f, 0.3f);
    CV3 CANNON_BODY_COLOR = glm::vec3(1.0f, 0.5f, 0.0f);
    const float cannonScale;
    CV3 cannonCorner;

private:
    /**
     * Constructorul este PRIVAT și inițializează
     * toți membrii 'const'.
     */
    Cannon2(CF topBlueBorderY, CF slotHeight, CF leftBarWidth)
        // Lista de inițializare
        : CANNON_BASE_COLOR{0.3f, 0.3f, 0.3f},
          CANNON_BODY_COLOR{1.0f, 0.5f, 0.0f},
          cannonScale( (slotHeight * 0.8f) / 1.78f ),
          cannonCorner( CalculateCorner(topBlueBorderY, slotHeight, leftBarWidth, this->cannonScale) )
    {
        // Constructorul este acum gol
    }

    ~Cannon2() = default;

    static glm::vec3 CalculateCorner(CF top, CF slot, CF left, CF scale)
    {
        CF slot1_CenterY = top - slot / 2.0f;
        CF slot_CenterX = left / 2.0f;
        CF baseWidth = scale * 0.8f;
        CF totalHeight = scale * 1.78f;

        return {
            slot_CenterX - baseWidth / 2.0f,
            slot1_CenterY - totalHeight / 2.0f,
            0
        };
    }
};