#include "SceneRenderer.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
    const sf::Color Panel(27, 38, 49);
    const sf::Color PanelInner(19, 30, 39);
    const sf::Color Muted(157, 174, 186);
    const sf::Color White(238, 243, 246);
    const sf::Color Cyan(100, 207, 204);
    const sf::Color Amber(245, 184, 90);
    const sf::Color Green(100, 206, 166);

    constexpr float Pi = 3.14159265358979323846f;

    float vectorLength(sf::Vector2f value)
    {
        return std::sqrt(value.x * value.x + value.y * value.y);
    }

    void drawLine(sf::RenderTarget& target, sf::Vector2f from, sf::Vector2f to,
        sf::Color color, float thickness = 1.5f)
    {
        const sf::Vector2f delta = { to.x - from.x, to.y - from.y };
        const float lineLength = vectorLength(delta);
        if (lineLength < 0.001f)
            return;

        sf::RectangleShape line({ lineLength, thickness });
        line.setOrigin({ 0.0f, thickness * 0.5f });
        line.setPosition(from);
        line.setRotation(sf::radians(std::atan2(delta.y, delta.x)));
        line.setFillColor(color);
        target.draw(line);
    }

    void drawArrow(sf::RenderTarget& target, sf::Vector2f from,
        sf::Vector2f to, sf::Color color, float thickness = 2.2f)
    {
        drawLine(target, from, to, color, thickness);
        const sf::Vector2f delta = { to.x - from.x, to.y - from.y };
        const float angle = std::atan2(delta.y, delta.x);
        constexpr float arrowLength = 10.0f;
        constexpr float arrowWidth = 5.0f;
        const sf::Vector2f base = {
            to.x - std::cos(angle) * arrowLength,
            to.y - std::sin(angle) * arrowLength
        };
        const sf::Vector2f perpendicular = {
            -std::sin(angle) * arrowWidth,
            std::cos(angle) * arrowWidth
        };

        sf::ConvexShape head(3);
        head.setPoint(0, to);
        head.setPoint(1, { base.x + perpendicular.x, base.y + perpendicular.y });
        head.setPoint(2, { base.x - perpendicular.x, base.y - perpendicular.y });
        head.setFillColor(color);
        target.draw(head);
    }

    void drawDashedLine(sf::RenderTarget& target, sf::Vector2f from,
        sf::Vector2f to, sf::Color color, float dashLength = 7.0f,
        float gap = 5.0f, float thickness = 1.0f)
    {
        const sf::Vector2f delta = { to.x - from.x, to.y - from.y };
        const float totalLength = vectorLength(delta);
        if (totalLength < 0.001f)
            return;

        const sf::Vector2f direction = { delta.x / totalLength, delta.y / totalLength };
        float cursor = 0.0f;
        while (cursor < totalLength)
        {
            const float end = std::min(cursor + dashLength, totalLength);
            drawLine(target,
                { from.x + direction.x * cursor, from.y + direction.y * cursor },
                { from.x + direction.x * end, from.y + direction.y * end },
                color, thickness);
            cursor += dashLength + gap;
        }
    }

    void drawCamera(sf::RenderTarget& target, sf::Vector2f position)
    {
        sf::RectangleShape body({ 27.0f, 19.0f });
        body.setOrigin({ 13.5f, 9.5f });
        body.setPosition(position);
        body.setFillColor(sf::Color(68, 87, 100));
        body.setOutlineColor(sf::Color(153, 177, 190));
        body.setOutlineThickness(1.0f);
        target.draw(body);

        sf::CircleShape lens(6.0f);
        lens.setOrigin({ 6.0f, 6.0f });
        lens.setPosition({ position.x + 12.0f, position.y });
        lens.setFillColor(Cyan);
        target.draw(lens);
    }

    void drawBoard(sf::RenderTarget& target, float x, float centerY,
        float halfHeight, const sf::Font& font)
    {
        drawLine(target, { x, centerY - halfHeight },
            { x, centerY + halfHeight }, sf::Color(218, 222, 209), 3.0f);
        for (int tick = -3; tick <= 3; ++tick)
        {
            const float y = centerY + static_cast<float>(tick) * halfHeight / 3.0f;
            drawLine(target, { x - 6.0f, y }, { x + 7.0f, y },
                sf::Color(218, 222, 209), 1.0f);
        }
        optics::drawText(target, font, "GRID", 10,
            { x - 16.0f, centerY + halfHeight + 4.0f }, Muted, true);
    }

    void drawImageDebug(sf::RenderTarget& target, const sf::Font& font,
        sf::FloatRect imageBounds, bool throughGlass,
        const optics::RayInfo& ray)
    {
        const sf::Vector2f center = {
            imageBounds.position.x + imageBounds.size.x * 0.5f,
            imageBounds.position.y + imageBounds.size.y * 0.5f
        };
        drawLine(target, { center.x - 22.0f, center.y },
            { center.x + 22.0f, center.y }, sf::Color(25, 72, 81), 1.3f);
        drawLine(target, { center.x, center.y - 22.0f },
            { center.x, center.y + 22.0f }, sf::Color(25, 72, 81), 1.3f);

        sf::CircleShape marker(5.5f);
        marker.setOrigin({ 5.5f, 5.5f });
        marker.setPosition(center);
        marker.setFillColor(sf::Color::Transparent);
        marker.setOutlineColor(sf::Color(25, 72, 81));
        marker.setOutlineThickness(1.5f);
        target.draw(marker);

        if (throughGlass)
        {
            const float pixelShift = std::clamp(ray.verticalShift * 48.0f, -70.0f, 70.0f);
            drawArrow(target, { center.x + 35.0f, center.y },
                { center.x + 35.0f, center.y - pixelShift }, Amber, 1.8f);
            optics::drawText(target, font, "shift", 10, { center.x + 43.0f,
                center.y - pixelShift * 0.5f - 6.0f }, Amber, true);
        }

        optics::drawText(target, font, "DEBUG / CENTER PIXEL", 10,
            { imageBounds.position.x + 9.0f, imageBounds.position.y + 8.0f },
            sf::Color(34, 66, 72), true);
    }

    void drawSideView(sf::RenderTarget& target, const sf::Font& font,
        sf::FloatRect bounds, bool throughGlass, bool debug,
        const optics::Parameters& parameters, const optics::RayInfo& ray)
    {
        optics::drawPanel(target, bounds, PanelInner, sf::Color(55, 74, 86));
        optics::drawText(target, font, "SIDE VIEW  /  PHYSICAL SETUP", 10,
            { bounds.position.x + 10.0f, bounds.position.y + 6.0f }, Muted, true);

        const float sceneLeft = bounds.position.x + 30.0f;
        const float sceneRight = bounds.position.x + bounds.size.x - 28.0f;
        const float sceneTop = bounds.position.y + 27.0f;
        const float sceneBottom = bounds.position.y + bounds.size.y - 19.0f;
        const float sceneWidth = sceneRight - sceneLeft;
        const float sceneHeight = sceneBottom - sceneTop;
        const float glassGridDistance = parameters.cameraToPlate +
            parameters.thickness + parameters.plateToBackground;
        const float totalDistance = throughGlass
            ? glassGridDistance
            : optics::RefractionModel::ReferenceCameraToGridDistance;

        const float cameraX = sceneLeft + 10.0f;
        const float boardX = sceneRight - 10.0f;
        const float firstBoundaryDistance = throughGlass
            ? parameters.cameraToPlate
            : totalDistance * 0.45f;
        const float plateThickness = throughGlass ? parameters.thickness : 0.0f;
        const float frontX = cameraX + sceneWidth *
            (firstBoundaryDistance / totalDistance);
        const float rearX = throughGlass
            ? frontX + sceneWidth * (plateThickness / totalDistance)
            : frontX;

        const float cameraWorldY = parameters.cameraY;
        const float frontWorldY = cameraWorldY + ray.incidentSlope * firstBoundaryDistance;
        const float rearWorldY = frontWorldY + ray.internalSlope * plateThickness;
        const float noGlassBoardWorldY = cameraWorldY +
            ray.incidentSlope * optics::RefractionModel::ReferenceCameraToGridDistance;
        const float boardWorldY = throughGlass
            ? rearWorldY + ray.incidentSlope * parameters.plateToBackground
            : noGlassBoardWorldY;
        const float maxAbsY = std::max({ 1.0f, std::abs(cameraWorldY),
            std::abs(frontWorldY), std::abs(rearWorldY),
            std::abs(boardWorldY), std::abs(noGlassBoardWorldY) });
        const float centerY = (sceneTop + sceneBottom) * 0.5f;
        const float verticalScale = (sceneHeight * 0.41f) / maxAbsY;
        const auto toScreenY = [centerY, verticalScale](float worldY)
        {
            return centerY - worldY * verticalScale;
        };

        const float cameraY = toScreenY(cameraWorldY);
        const float yFront = toScreenY(frontWorldY);
        const float yRear = toScreenY(rearWorldY);
        const float yBoard = toScreenY(throughGlass ? boardWorldY : noGlassBoardWorldY);
        const float boardHalfHeight = sceneHeight * 0.40f;

        drawDashedLine(target, { cameraX + 16.0f, centerY },
            { boardX - 7.0f, centerY }, sf::Color(89, 107, 118, 130), 5.0f, 5.0f, 1.0f);
        drawBoard(target, boardX, centerY, boardHalfHeight, font);
        drawCamera(target, { cameraX, cameraY });
        optics::drawText(target, font, "CAMERA", 10,
            { cameraX - 23.0f, cameraY + 13.0f }, Muted, true);

        if (throughGlass)
        {
            const float visibleThickness = std::max(7.0f, rearX - frontX);
            sf::RectangleShape plate({ visibleThickness, sceneHeight * 0.78f });
            plate.setPosition({ frontX, centerY - sceneHeight * 0.39f });
            plate.setFillColor(sf::Color(79, 159, 184, 48));
            plate.setOutlineColor(sf::Color(100, 207, 204, 170));
            plate.setOutlineThickness(1.0f);
            target.draw(plate);
            drawLine(target, { frontX, centerY - sceneHeight * 0.39f },
                { frontX, centerY + sceneHeight * 0.39f }, Cyan, 1.4f);
            drawLine(target, { frontX + visibleThickness, centerY - sceneHeight * 0.39f },
                { frontX + visibleThickness, centerY + sceneHeight * 0.39f }, Cyan, 1.4f);
            optics::drawText(target, font, "GLASS", 9,
                { frontX + visibleThickness * 0.5f - 15.0f,
                  centerY + sceneHeight * 0.40f + 2.0f }, Cyan, true);
        }
        else
        {
            drawDashedLine(target, { frontX, centerY - sceneHeight * 0.35f },
                { frontX, centerY + sceneHeight * 0.35f },
                sf::Color(122, 139, 149, 120), 4.0f, 4.0f, 1.0f);
            optics::drawText(target, font, "NO PLATE", 9,
                { frontX - 22.0f, centerY + sceneHeight * 0.40f + 2.0f }, Muted, true);
        }

        if (!debug)
            return;

        if (throughGlass)
        {
            const sf::Vector2f p0(cameraX + 14.0f, cameraY);
            const sf::Vector2f p1(frontX, yFront);
            const sf::Vector2f p2(rearX, yRear);
            const sf::Vector2f p3(boardX - 3.0f, yBoard);

            drawArrow(target, p0, p1, Amber, 2.4f);
            drawArrow(target, p1, p2, Cyan, 2.4f);
            drawArrow(target, p2, p3, Green, 2.4f);

            drawDashedLine(target, { frontX - 17.0f, yFront },
                { frontX + 17.0f, yFront }, sf::Color(235, 239, 242, 210), 4.0f, 3.0f, 1.0f);
            drawDashedLine(target, { rearX - 17.0f, yRear },
                { rearX + 17.0f, yRear }, sf::Color(235, 239, 242, 210), 4.0f, 3.0f, 1.0f);

            for (const sf::Vector2f point : { p1, p2 })
            {
                sf::CircleShape dot(3.5f);
                dot.setOrigin({ 3.5f, 3.5f });
                dot.setPosition(point);
                dot.setFillColor(White);
                target.draw(dot);
            }

            optics::drawText(target, font, "theta1=" +
                std::to_string(std::abs(ray.theta1 * 180.0f / Pi)).substr(0, 4) + " deg",
                9, { frontX - 66.0f, yFront - 21.0f }, Amber, true);
            optics::drawText(target, font, "theta2=" +
                std::to_string(std::abs(ray.theta2 * 180.0f / Pi)).substr(0, 4) + " deg",
                9, { frontX + 2.0f, yFront + 8.0f }, Cyan, true);
            optics::drawText(target, font, "theta3=" +
                std::to_string(std::abs(ray.theta3 * 180.0f / Pi)).substr(0, 4) + " deg",
                9, { rearX + 7.0f, yRear - 19.0f }, Green, true);
            optics::drawText(target, font, "parallel exit", 9,
                { boardX - 88.0f, yBoard + 8.0f }, Green, true);
        }
        else
        {
            const sf::Vector2f p0(cameraX + 14.0f, cameraY);
            const sf::Vector2f p1(boardX - 3.0f, yBoard);
            drawArrow(target, p0, p1, Amber, 2.4f);
            optics::drawText(target, font, "one straight ray / no refraction", 9,
                { cameraX + 85.0f, std::min(cameraY, yBoard) - 16.0f }, Amber, true);
        }

        const std::string statusText = throughGlass
            ? "d=" + std::to_string(parameters.thickness).substr(0, 4) + " m   n=" +
                std::to_string(parameters.refractiveIndex).substr(0, 4) +
                "   deltaY=" + std::to_string(ray.verticalShift).substr(0, 6) + " m"
            : "REFERENCE GRID  /  deltaY=0.000 m";
        optics::drawText(target, font, statusText, 9,
            { bounds.position.x + 10.0f, bounds.position.y + bounds.size.y - 14.0f },
            White, false);
    }
}

namespace optics
{
    sf::FloatRect SceneRenderer::debugButtonBounds(sf::FloatRect panelBounds)
    {
        return sf::FloatRect(
            { panelBounds.position.x + panelBounds.size.x - 126.0f,
              panelBounds.position.y + 10.0f },
            { 108.0f, 27.0f });
    }

    void SceneRenderer::drawCase(sf::RenderTarget& target, const sf::Font& font,
        const sf::Texture& texture, sf::FloatRect panelBounds,
        const std::string& title, const std::string& subtitle,
        bool throughGlass, bool debug, const Parameters& parameters,
        const RayInfo& ray, const Button& debugButton)
    {
        drawPanel(target, panelBounds, Panel, sf::Color(57, 75, 88));
        drawText(target, font, title, 14,
            { panelBounds.position.x + 18.0f, panelBounds.position.y + 13.0f },
            throughGlass ? Cyan : White, true);
        drawText(target, font, subtitle, 10,
            { panelBounds.position.x + 18.0f, panelBounds.position.y + 32.0f }, Muted);
        debugButton.draw(target, font, debug, false);

        const float imageWidth = panelBounds.size.x - 40.0f;
        const float imageHeight = imageWidth *
            static_cast<float>(RefractionModel::ImageHeight) /
            static_cast<float>(RefractionModel::ImageWidth);
        const sf::FloatRect imageBounds(
            { panelBounds.position.x + 20.0f, panelBounds.position.y + 54.0f },
            { imageWidth, imageHeight });

        sf::Sprite image(texture);
        image.setPosition(imageBounds.position);
        image.setScale({ imageBounds.size.x / static_cast<float>(RefractionModel::ImageWidth),
            imageBounds.size.y / static_cast<float>(RefractionModel::ImageHeight) });
        target.draw(image);

        if (debug)
            drawImageDebug(target, font, imageBounds, throughGlass, ray);

        const sf::FloatRect sideBounds(
            { panelBounds.position.x + 20.0f,
              imageBounds.position.y + imageBounds.size.y + 14.0f },
            { imageWidth, panelBounds.size.y - (imageBounds.position.y - panelBounds.position.y) -
                imageBounds.size.y - 24.0f });
        drawSideView(target, font, sideBounds, throughGlass, debug, parameters, ray);
    }

    void SceneRenderer::drawDivider(sf::RenderTarget& target, float x,
        float top, float bottom)
    {
        drawLine(target, { x, top }, { x, bottom },
            sf::Color(120, 139, 149, 170), 1.0f);
    }
}
