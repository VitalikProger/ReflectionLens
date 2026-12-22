#include "Ui.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <utility>

namespace optics
{
    namespace
    {
        std::string formatValue(float value, int precision)
        {
            std::ostringstream stream;
            stream << std::fixed << std::setprecision(precision) << value;
            return stream.str();
        }
    }

    Slider::Slider(std::string label, std::string unit, float minValue, float maxValue,
        float value, sf::Vector2f position, float width, int precision)
        : m_label(std::move(label)),
          m_unit(std::move(unit)),
          m_minValue(minValue),
          m_maxValue(maxValue),
          m_value(std::clamp(value, minValue, maxValue)),
          m_position(position),
          m_width(width),
          m_precision(precision)
    {
    }

    void Slider::draw(sf::RenderTarget& target, const sf::Font& font) const
    {
        const float range = std::max(0.0001f, m_maxValue - m_minValue);
        const float normalized = (m_value - m_minValue) / range;
        const float trackY = m_position.y + 43.0f;

        drawText(target, font, m_label, 15, m_position, sf::Color(177, 190, 201));
        const std::string formattedValue = formatValue(m_value, m_precision) +
            (m_unit.empty() ? "" : " " + m_unit);
        drawText(target, font, formattedValue, 15,
            { m_position.x + m_width - 112.0f, m_position.y - 1.0f },
            sf::Color(244, 247, 249), true);

        sf::RectangleShape track({ m_width, 5.0f });
        track.setPosition({ m_position.x, trackY });
        track.setFillColor(sf::Color(66, 82, 91));
        target.draw(track);

        sf::RectangleShape filled({ m_width * normalized, 5.0f });
        filled.setPosition({ m_position.x, trackY });
        filled.setFillColor(sf::Color(80, 190, 165));
        target.draw(filled);

        sf::CircleShape knob(8.0f);
        knob.setOrigin({ 8.0f, 8.0f });
        knob.setPosition({ m_position.x + m_width * normalized, trackY + 2.5f });
        knob.setFillColor(sf::Color(241, 245, 242));
        knob.setOutlineColor(sf::Color(38, 50, 59));
        knob.setOutlineThickness(2.0f);
        target.draw(knob);
    }

    bool Slider::hitTest(sf::Vector2f point) const
    {
        const float trackY = m_position.y + 43.0f;
        return point.x >= m_position.x - 8.0f &&
            point.x <= m_position.x + m_width + 8.0f &&
            point.y >= trackY - 14.0f && point.y <= trackY + 16.0f;
    }

    void Slider::setFromMouseX(float mouseX)
    {
        const float normalized = std::clamp((mouseX - m_position.x) / m_width, 0.0f, 1.0f);
        m_value = m_minValue + normalized * (m_maxValue - m_minValue);
    }

    void Slider::setValue(float value)
    {
        m_value = std::clamp(value, m_minValue, m_maxValue);
    }

    float Slider::getValue() const { return m_value; }
    bool Slider::isDragging() const { return m_dragging; }
    void Slider::setDragging(bool dragging) { m_dragging = dragging; }

    Button::Button(std::string label, sf::FloatRect bounds)
        : m_label(std::move(label)), m_bounds(bounds)
    {
    }

    void Button::draw(sf::RenderTarget& target, const sf::Font& font,
        bool active, bool accent) const
    {
        sf::RectangleShape shape(m_bounds.size);
        shape.setPosition(m_bounds.position);
        shape.setFillColor(active ? sf::Color(51, 101, 100) :
            (accent ? sf::Color(54, 117, 105) : sf::Color(38, 53, 65)));
        shape.setOutlineThickness(1.0f);
        shape.setOutlineColor(active ? sf::Color(105, 202, 177) :
            sf::Color(80, 99, 112));
        target.draw(shape);

        sf::Text text(font, m_label, 14);
        text.setFillColor(sf::Color(239, 244, 246));
        const sf::FloatRect local = text.getLocalBounds();
        text.setOrigin({ local.position.x + local.size.x * 0.5f,
            local.position.y + local.size.y * 0.5f });
        text.setPosition({ m_bounds.position.x + m_bounds.size.x * 0.5f,
            m_bounds.position.y + m_bounds.size.y * 0.5f - 1.0f });
        target.draw(text);
    }

    bool Button::contains(sf::Vector2f point) const
    {
        return point.x >= m_bounds.position.x &&
            point.y >= m_bounds.position.y &&
            point.x <= m_bounds.position.x + m_bounds.size.x &&
            point.y <= m_bounds.position.y + m_bounds.size.y;
    }

    void Button::setLabel(std::string label)
    {
        m_label = std::move(label);
    }

    void drawText(sf::RenderTarget& target, const sf::Font& font,
        const std::string& utf8, unsigned int size, sf::Vector2f position,
        sf::Color color, bool bold)
    {
        sf::Text text(font, utf8, size);
        text.setPosition(position);
        text.setFillColor(color);
        if (bold)
            text.setStyle(sf::Text::Bold);
        target.draw(text);
    }

    void drawPanel(sf::RenderTarget& target, sf::FloatRect bounds,
        sf::Color fill, sf::Color outline)
    {
        sf::RectangleShape panel(bounds.size);
        panel.setPosition(bounds.position);
        panel.setFillColor(fill);
        panel.setOutlineThickness(1.0f);
        panel.setOutlineColor(outline);
        target.draw(panel);
    }
}
