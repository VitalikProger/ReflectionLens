#pragma once

#include <SFML/Graphics/Color.hpp>

#include <cstdint>
#include <vector>

namespace optics
{
    struct Parameters
    {
        float thickness = 1.50f;
        float refractiveIndex = 1.50f;
        float cameraY = -3.20f;
        float cameraToPlate = 2.80f;
        float plateToBackground = 2.40f;
        float cameraTiltDegrees = 0.0f;
    };

    struct RayInfo
    {
        float theta1 = 0.0f;
        float theta2 = 0.0f;
        float theta3 = 0.0f;
        float incidentSlope = 0.0f;
        float internalSlope = 0.0f;

        float lateralShift = 0.0f;
        float verticalShift = 0.0f;
        bool totalInternalReflection = false;
    };

    class RefractionModel
    {
    public:
        static constexpr unsigned int ImageWidth = 640;
        static constexpr unsigned int ImageHeight = 280;

        static constexpr float ReferenceCameraToGridDistance = 6.70f;

        explicit RefractionModel(Parameters parameters = {});

        void setParameters(const Parameters& parameters);
        const Parameters& getParameters() const;

        RayInfo traceCentralRay() const;
        void renderImage(bool throughGlass, std::vector<std::uint8_t>& rgba) const;

        static float clamp(float value, float minValue, float maxValue);

    private:
        Parameters m_parameters;

        static float distanceToGrid(float value, float spacing);
        static sf::Color sampleBackground(float u, float v);
        float centralRaySlope() const;
    };
}
