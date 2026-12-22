#include "RefractionModel.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    constexpr float Pi = 3.14159265358979323846f;
    constexpr float HorizontalSlopeRange = 0.53f;
    constexpr float VerticalSlopeRange = 0.39f;

    constexpr float MaxCentralAngleDegrees = 89.0f;
    constexpr float Epsilon = 1.0e-6f;

    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
    };

    Vec3 add(const Vec3& a, const Vec3& b)
    {
        return { a.x + b.x, a.y + b.y, a.z + b.z };
    }

    Vec3 multiply(const Vec3& value, float scalar)
    {
        return { value.x * scalar, value.y * scalar, value.z * scalar };
    }

    float dot(const Vec3& a, const Vec3& b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    Vec3 normalized(const Vec3& value)
    {
        const float lengthSquared = dot(value, value);
        if (lengthSquared <= Epsilon * Epsilon)
            return { 1.0f, 0.0f, 0.0f };

        return multiply(value, 1.0f / std::sqrt(lengthSquared));
    }

    // Vector form of Snell's law. The interfaces are perpendicular to +X,
    // therefore the normal points in the direction in which the ray travels.
    // Tangential direction components are scaled by n1/n2.
    bool refractDirection(const Vec3& incident, float n1, float n2, Vec3& transmitted)
    {
        const Vec3 direction = normalized(incident);
        const float cosIncident = direction.x;
        if (cosIncident <= Epsilon)
            return false;

        const float ratio = n1 / n2;
        const Vec3 tangential = { 0.0f, direction.y * ratio, direction.z * ratio };
        const float sinTransmittedSquared = dot(tangential, tangential);

        if (sinTransmittedSquared > 1.0f + Epsilon)
            return false; // Total internal reflection.

        const float cosTransmitted = std::sqrt(std::max(0.0f,
            1.0f - sinTransmittedSquared));
        transmitted = normalized({ cosTransmitted, tangential.y, tangential.z });
        return true;
    }

    Vec3 intersectPlaneX(const Vec3& origin, const Vec3& direction, float planeX)
    {
        if (std::abs(direction.x) <= Epsilon)
            return origin;

        const float distanceAlongRay = (planeX - origin.x) / direction.x;
        return add(origin, multiply(direction, distanceAlongRay));
    }

    sf::Color blend(sf::Color a, sf::Color b, float t)
    {
        t = std::clamp(t, 0.0f, 1.0f);
        const auto channel = [t](std::uint8_t first, std::uint8_t second)
        {
            return static_cast<std::uint8_t>(static_cast<float>(first) +
                (static_cast<float>(second) - static_cast<float>(first)) * t);
        };
        return { channel(a.r, b.r), channel(a.g, b.g), channel(a.b, b.b), 255 };
    }


    enum class MarkerShape
    {
        Circle,
        Square,
        Diamond,
        Triangle
    };

    struct Marker
    {
        float x;
        float y;
        float radius;
        float border;
        sf::Color outline;
        sf::Color fill;
        MarkerShape shape;
    };

    const std::array<Marker, 35>& calibrationMarkers()
    {
        static const std::array<Marker, 35> markers = {{
            { -2.45f, -17.55f, 0.18f, 0.036f, sf::Color(194, 109, 35), sf::Color(255, 192, 111), MarkerShape::Diamond },
            {  2.35f, -17.20f, 0.17f, 0.034f, sf::Color(167, 64, 112), sf::Color(245, 145, 191), MarkerShape::Triangle },
            { -0.10f, -16.70f, 0.16f, 0.032f, sf::Color(35, 130, 130),  sf::Color(130, 224, 209), MarkerShape::Circle },
            {  2.50f, -11.35f, 0.17f, 0.034f, sf::Color(170, 114, 39), sf::Color(249, 205, 115), MarkerShape::Triangle },
            { -2.50f, -11.10f, 0.17f, 0.034f, sf::Color(176, 75, 141), sf::Color(245, 153, 213), MarkerShape::Diamond },
            { -0.05f, -10.75f, 0.16f, 0.032f, sf::Color(29, 128, 156),  sf::Color(130, 219, 239), MarkerShape::Circle },
            {  1.25f,  -8.10f, 0.17f, 0.034f, sf::Color(133, 91, 177), sf::Color(203, 163, 247), MarkerShape::Diamond },
            { -2.65f,  -7.85f, 0.17f, 0.034f, sf::Color(29, 119, 160),  sf::Color(121, 205, 239), MarkerShape::Circle },
            { -0.75f,  -7.25f, 0.15f, 0.030f, sf::Color(173, 75, 58),  sf::Color(255, 162, 143), MarkerShape::Triangle },
            {  2.75f,  -7.15f, 0.15f, 0.030f, sf::Color(39, 133, 91),  sf::Color(141, 224, 164), MarkerShape::Square },

            { -0.25f, -2.20f, 0.18f, 0.035f, sf::Color(49, 133, 87),  sf::Color(153, 226, 155), MarkerShape::Circle },
            { -2.90f, -2.05f, 0.17f, 0.035f, sf::Color(177, 52, 74),  sf::Color(255, 145, 159), MarkerShape::Diamond },
            {  1.20f, -1.75f, 0.16f, 0.032f, sf::Color(172, 127, 31), sf::Color(255, 216, 105), MarkerShape::Square },
            {  2.95f, -1.55f, 0.14f, 0.030f, sf::Color(118, 126, 46), sf::Color(211, 224, 112), MarkerShape::Diamond },
            { -1.55f, -0.65f, 0.15f, 0.032f, sf::Color(199, 100, 38), sf::Color(255, 183, 104), MarkerShape::Triangle },
            { -2.75f,  0.00f, 0.13f, 0.028f, sf::Color(183, 82, 42),  sf::Color(255, 174, 123), MarkerShape::Square },
            {  2.55f,  0.55f, 0.16f, 0.032f, sf::Color(25, 133, 154), sf::Color(115, 224, 242), MarkerShape::Circle },
            {  0.45f,  0.85f, 0.14f, 0.030f, sf::Color(38, 104, 173), sf::Color(137, 196, 255), MarkerShape::Diamond },
            { -2.20f,  1.85f, 0.16f, 0.032f, sf::Color(115, 77, 180), sf::Color(190, 160, 255), MarkerShape::Circle },
            {  1.85f,  2.05f, 0.17f, 0.035f, sf::Color(177, 61, 136), sf::Color(255, 148, 212), MarkerShape::Triangle },
            { -0.95f,  2.15f, 0.15f, 0.030f, sf::Color(27, 139, 143), sf::Color(115, 226, 218), MarkerShape::Square },
            {  0.05f,  2.40f, 0.13f, 0.028f, sf::Color(113, 69, 157), sf::Color(203, 151, 238), MarkerShape::Circle },

            { -2.60f,  6.35f, 0.16f, 0.032f, sf::Color(56, 110, 178), sf::Color(142, 189, 255), MarkerShape::Square },
            {  2.55f,  6.55f, 0.16f, 0.032f, sf::Color(38, 139, 94),  sf::Color(141, 225, 175), MarkerShape::Circle },
            { -0.25f,  7.10f, 0.18f, 0.036f, sf::Color(160, 112, 33), sf::Color(250, 209, 113), MarkerShape::Triangle },
            { -2.70f, 15.20f, 0.17f, 0.034f, sf::Color(157, 71, 166), sf::Color(224, 152, 238), MarkerShape::Diamond },
            {  1.20f, 15.60f, 0.17f, 0.034f, sf::Color(186, 73, 63),  sf::Color(255, 159, 143), MarkerShape::Square },
            { -0.90f, 16.25f, 0.15f, 0.030f, sf::Color(25, 128, 150), sf::Color(121, 218, 234), MarkerShape::Circle },
            {  2.85f, 16.70f, 0.16f, 0.032f, sf::Color(126, 135, 44), sf::Color(218, 225, 119), MarkerShape::Triangle },

            { -2.70f,  81.75f, 0.18f, 0.036f, sf::Color(29, 116, 165), sf::Color(126, 207, 248), MarkerShape::Circle },
            { -0.10f,  82.50f, 0.17f, 0.034f, sf::Color(176, 77, 47), sf::Color(255, 171, 126), MarkerShape::Diamond },
            {  2.55f,  83.10f, 0.17f, 0.034f, sf::Color(123, 80, 177), sf::Color(205, 160, 255), MarkerShape::Square },
            { -2.45f, 380.10f, 0.18f, 0.036f, sf::Color(35, 137, 112), sf::Color(132, 229, 188), MarkerShape::Triangle },
            {  0.15f, 380.65f, 0.17f, 0.034f, sf::Color(185, 91, 42), sf::Color(255, 187, 116), MarkerShape::Circle },
            {  2.55f, 381.25f, 0.18f, 0.036f, sf::Color(156, 63, 130), sf::Color(239, 143, 205), MarkerShape::Diamond }
        }};
        return markers;
    }

    bool insideMarkerShape(float dx, float dy, float radius, MarkerShape shape)
    {
        switch (shape)
        {
        case MarkerShape::Circle:
            return dx * dx + dy * dy <= radius * radius;
        case MarkerShape::Square:
            return std::max(std::abs(dx), std::abs(dy)) <= radius;
        case MarkerShape::Diamond:
            return std::abs(dx) + std::abs(dy) <= radius * 1.40f;
        case MarkerShape::Triangle:
        {
            if (dy < -radius || dy > radius)
                return false;
            const float halfWidth = (dy + radius) * 0.5f;
            return std::abs(dx) <= halfWidth;
        }
        }
        return false;
    }
}

namespace optics
{
    RefractionModel::RefractionModel(Parameters parameters)
    {
        setParameters(parameters);
    }

    void RefractionModel::setParameters(const Parameters& parameters)
    {
        m_parameters.thickness = clamp(parameters.thickness, 0.10f, 3.00f);
        m_parameters.refractiveIndex = clamp(parameters.refractiveIndex, 1.00f, 2.40f);
        m_parameters.cameraY = clamp(parameters.cameraY, -5.00f, 5.00f);
        m_parameters.cameraToPlate = clamp(parameters.cameraToPlate, 1.00f, 5.00f);
        m_parameters.plateToBackground = clamp(parameters.plateToBackground, 1.00f, 8.00f);
        m_parameters.cameraTiltDegrees = clamp(parameters.cameraTiltDegrees, -90.0f, 90.0f);
    }

    const Parameters& RefractionModel::getParameters() const
    {
        return m_parameters;
    }

    float RefractionModel::clamp(float value, float minValue, float maxValue)
    {
        return std::max(minValue, std::min(value, maxValue));
    }

    float RefractionModel::centralRaySlope() const
    {
        const float referenceDistance = ReferenceCameraToGridDistance;

        const float positionAngle = std::atan2(-m_parameters.cameraY, referenceDistance);
        const float cameraTilt = m_parameters.cameraTiltDegrees * Pi / 180.0f;
        const float centralAngle = clamp(positionAngle + cameraTilt,
            -MaxCentralAngleDegrees * Pi / 180.0f,
            MaxCentralAngleDegrees * Pi / 180.0f);

        return std::tan(centralAngle);
    }

    RayInfo RefractionModel::traceCentralRay() const
    {
        RayInfo result;

        const float totalDistance = m_parameters.cameraToPlate +
            m_parameters.thickness + m_parameters.plateToBackground;
        const Vec3 cameraOrigin = { 0.0f, 0.0f, m_parameters.cameraY };
        const Vec3 incidentDirection = normalized({ 1.0f, 0.0f, centralRaySlope() });

        Vec3 insideDirection;
        if (!refractDirection(incidentDirection, 1.0f,
            m_parameters.refractiveIndex, insideDirection))
        {
            result.totalInternalReflection = true;
            return result;
        }

        const Vec3 frontPoint = intersectPlaneX(cameraOrigin, incidentDirection,
            m_parameters.cameraToPlate);
        const Vec3 rearPoint = intersectPlaneX(frontPoint, insideDirection,
            m_parameters.cameraToPlate + m_parameters.thickness);

        Vec3 outgoingDirection;
        if (!refractDirection(insideDirection, m_parameters.refractiveIndex,
            1.0f, outgoingDirection))
        {
            result.totalInternalReflection = true;
            return result;
        }

        const Vec3 gridPointThroughGlass = intersectPlaneX(rearPoint,
            outgoingDirection, totalDistance);
        const Vec3 gridPointWithoutGlass = intersectPlaneX(cameraOrigin,
            incidentDirection, totalDistance);

        result.incidentSlope = incidentDirection.z / incidentDirection.x;
        result.internalSlope = insideDirection.z / insideDirection.x;
        result.theta1 = std::atan2(incidentDirection.z, incidentDirection.x);
        result.theta2 = std::atan2(insideDirection.z, insideDirection.x);
        result.theta3 = std::atan2(outgoingDirection.z, outgoingDirection.x);

        // The signed shift is measured on the plane of the calibration grid.
        result.verticalShift = gridPointThroughGlass.z - gridPointWithoutGlass.z;
        result.lateralShift = m_parameters.thickness *
            std::sin(result.theta1 - result.theta2) / std::cos(result.theta2);

        return result;
    }

    float RefractionModel::distanceToGrid(float value, float spacing)
    {
        return std::abs(value - std::round(value / spacing) * spacing);
    }

    sf::Color RefractionModel::sampleBackground(float u, float v)
    {
        constexpr float tileSize = 0.50f;
        const int tileX = static_cast<int>(std::floor(u / tileSize));
        const int tileY = static_cast<int>(std::floor(v / tileSize));
        const bool alternate = ((tileX + tileY) & 1) != 0;

        sf::Color color = alternate
            ? sf::Color(245, 240, 222)
            : sf::Color(235, 231, 211);

        const float minorLine = std::min(distanceToGrid(u, 0.25f), distanceToGrid(v, 0.25f));
        if (minorLine < 0.010f)
            color = blend(color, sf::Color(175, 184, 176), 0.55f);

        const float majorLine = std::min(distanceToGrid(u, 1.0f), distanceToGrid(v, 1.0f));
        if (majorLine < 0.018f)
            color = sf::Color(76, 105, 111);

        if (distanceToGrid(u, 1.0f) < 0.026f && std::abs(v) < 0.025f)
            color = sf::Color(29, 88, 105);
        if (distanceToGrid(v, 1.0f) < 0.026f && std::abs(u) < 0.025f)
            color = sf::Color(29, 88, 105);

        const auto& markers = calibrationMarkers();
        constexpr float MarkerVerticalSearchRange = 0.32f;
        const auto firstMarker = std::lower_bound(markers.begin(), markers.end(),
            v - MarkerVerticalSearchRange,
            [](const Marker& marker, float minimumY) { return marker.y < minimumY; });

        for (auto markerIt = firstMarker; markerIt != markers.end() &&
            markerIt->y <= v + MarkerVerticalSearchRange; ++markerIt)
        {
            const Marker& marker = *markerIt;
            const float dx = u - marker.x;
            const float dy = v - marker.y;
            const float outerRadius = marker.radius + marker.border;
            const float innerRadius = std::max(0.0f, marker.radius - marker.border);
            if (!insideMarkerShape(dx, dy, outerRadius, marker.shape))
                continue;

            color = insideMarkerShape(dx, dy, innerRadius, marker.shape)
                ? marker.fill : marker.outline;
        }

        return color;
    }

    void RefractionModel::renderImage(bool throughGlass, std::vector<std::uint8_t>& rgba) const
    {
        const std::size_t pixelCount = static_cast<std::size_t>(ImageWidth) * ImageHeight;
        rgba.resize(pixelCount * 4);

        const float thickness = m_parameters.thickness;
        const float index = m_parameters.refractiveIndex;
        const float cameraToPlate = m_parameters.cameraToPlate;
        const float plateToBackground = m_parameters.plateToBackground;
        const float glassGridDistance = cameraToPlate + thickness + plateToBackground;
        const float referenceDistance = ReferenceCameraToGridDistance;
        const float centralSlopeV = centralRaySlope();
        const float cameraY = m_parameters.cameraY;

        const float indexSquared = index * index;
        const float indexTerm = indexSquared - 1.0f;

        for (unsigned int y = 0; y < ImageHeight; ++y)
        {
            const float normalizedV = 1.0f - (static_cast<float>(y) /
                static_cast<float>(ImageHeight - 1)) * 2.0f;
            const float slopeV = centralSlopeV + normalizedV * VerticalSlopeRange;
            const float slopeVSquared = slopeV * slopeV;

            for (unsigned int x = 0; x < ImageWidth; ++x)
            {
                const float normalizedU = (static_cast<float>(x) /
                    static_cast<float>(ImageWidth - 1)) * 2.0f - 1.0f;
                const float slopeU = normalizedU * HorizontalSlopeRange;

                float worldU = 0.0f;
                float worldV = 0.0f;

                if (!throughGlass)
                {
                    worldU = slopeU * referenceDistance;
                    worldV = cameraY + slopeV * referenceDistance;
                }
                else if (index <= 1.000001f)
                {
                    worldU = slopeU * glassGridDistance;
                    worldV = cameraY + slopeV * glassGridDistance;
                }
                else
                {
                    const float slopeUSquared = slopeU * slopeU;
                    const float denominator = std::sqrt(indexSquared +
                        indexTerm * (slopeUSquared + slopeVSquared));
                    const float insideSlopeU = slopeU / denominator;
                    const float insideSlopeV = slopeV / denominator;

                    worldU = slopeU * (cameraToPlate + plateToBackground) +
                        insideSlopeU * thickness;
                    worldV = cameraY + slopeV * (cameraToPlate + plateToBackground) +
                        insideSlopeV * thickness;
                }

                const sf::Color color = sampleBackground(worldU, worldV);
                const std::size_t offset =
                    (static_cast<std::size_t>(y) * ImageWidth + x) * 4;
                rgba[offset + 0] = color.r;
                rgba[offset + 1] = color.g;
                rgba[offset + 2] = color.b;
                rgba[offset + 3] = 255;
            }
        }
    }
}
