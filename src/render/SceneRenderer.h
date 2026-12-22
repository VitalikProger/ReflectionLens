#pragma once

#include "../model/RefractionModel.h"
#include "../ui/Ui.h"

#include <SFML/Graphics.hpp>

namespace optics
{
    class SceneRenderer
    {
    public:
        static sf::FloatRect debugButtonBounds(sf::FloatRect panelBounds);

        static void drawCase(sf::RenderTarget& target, const sf::Font& font,
            const sf::Texture& texture, sf::FloatRect panelBounds,
            const std::string& title, const std::string& subtitle,
            bool throughGlass, bool debug, const Parameters& parameters,
            const RayInfo& ray, const Button& debugButton);

        static void drawDivider(sf::RenderTarget& target, float x,
            float top, float bottom);
    };
}
