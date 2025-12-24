#pragma once

#include "utils/glm_utils.h"


namespace transform2D
{
    // Translate matrix
    inline glm::mat3 Translate(CF translateX, CF translateY)
    {
        return transpose(
            glm::mat3(1, 0, translateX,
                0, 1, translateY,
                0, 0, 1)
        );

    }


    // Scale matrix
    inline glm::mat3 Scale(CF scaleX, CF scaleY)
    {
        return transpose(
            glm::mat3(scaleX, 0, 0,
                0, scaleY, 0,
                0, 0, 1)
        );

    }

    // Rotate matrix
    inline glm::mat3 Rotate(CF radians)
    {
        return glm::transpose(
            glm::mat3(cos(radians), -sin(radians), 0,
                sin(radians), cos(radians), 0,
                0, 0, 1)
        );

    }

    inline glm::mat3 Forfecare(CF tx, CF ty)
    {
        return glm::transpose(
            glm::mat3(1, 0, 0,
                tx, 1, 0,
                0, 0, 1)
        );
    }
}   // namespace transform2D
