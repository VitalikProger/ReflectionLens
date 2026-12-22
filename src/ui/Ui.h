#pragma once

#include <SFML/Graphics.hpp>

#include <string>

namespace optics
{
    class Slider
    {
    public:
        Slider(std::string label, std::string unit, float minValue, float maxValue,
            float value, sf::Vector2f position, float width, int precision = 2);

        void draw(sf::RenderTarget& target, const sf::Font& font) const;
        bool hitTest(sf::Vector2f point) const;
        void setFromMouseX(float mouseX);
        void setValue(float value);

        float getValue() const;
        bool isDragging() const;
        void setDragging(bool dragging);

    private:
        std::string m_label;
        std::string m_unit;
        float m_minValue;
        float m_maxValue;
        float m_value;
        sf::Vector2f m_position;
        float m_width;
        int m_precision;
        bool m_dragging = false;
    };

    class Button
    {
    public:
        Button(std::string label, sf::FloatRect bounds);

        void draw(sf::RenderTarget& target, const sf::Font& font,
            bool active = false, bool accent = false) const;
        bool contains(sf::Vector2f point) const;
        void setLabel(std::string label);

    private:
        std::string m_label;
        sf::FloatRect m_bounds;
    };

    void drawText(sf::RenderTarget& target, const sf::Font& font,
        const std::string& utf8, unsigned int size, sf::Vector2f position,
        sf::Color color = sf::Color(231, 236, 241), bool bold = false);

    void drawPanel(sf::RenderTarget& target, sf::FloatRect bounds,
        sf::Color fill = sf::Color(27, 38, 49),
        sf::Color outline = sf::Color(57, 75, 88));
}
