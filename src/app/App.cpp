#include "App.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace
{
    constexpr unsigned int WindowWidth = 1440;
    constexpr unsigned int WindowHeight = 1000;
    constexpr const char* WindowTitle = "Refraction Lab | Plane-parallel glass plate | SFML 3.1.0";

    const sf::Color Background(17, 26, 34);
    const sf::Color Muted(157, 174, 186);
    const sf::Color White(238, 243, 246);
    const sf::Color Cyan(100, 207, 204);

    sf::FloatRect leftPanelBounds()
    {
        return sf::FloatRect({ 24.0f, 100.0f }, { 680.0f, 500.0f });
    }

    sf::FloatRect rightPanelBounds()
    {
        return sf::FloatRect({ 736.0f, 100.0f }, { 680.0f, 500.0f });
    }
}

namespace optics
{
    App::App()
        : m_window(sf::VideoMode::getDesktopMode(), WindowTitle, sf::State::Fullscreen),
          m_model(),
          m_thicknessSlider("Plate thickness", "m", 0.10f, 5.00f, 1.50f,
              { 44.0f, 680.0f }, 400.0f, 2),
          m_indexSlider("Glass refractive index (n)", "", 1.00f, 10.00f, 1.50f,
              { 500.0f, 680.0f }, 400.0f, 2),
          m_cameraHeightSlider("Camera vertical position", "m", -7.00f, 7.00f, 0.f,
              { 956.0f, 680.0f }, 400.0f, 2),
          m_cameraDistanceSlider("Camera to plate", "m", 1.00f, 5.00f, 2.80f,
              { 44.0f, 800.0f }, 400.0f, 2),
          m_gridDistanceSlider("Plate to calibration grid", "m", 1.00f, 8.00f, 2.40f,
              { 500.0f, 800.0f }, 400.0f, 2),
          m_cameraTiltSlider("Camera tilt", "deg", -70.0f, 70.0f, 14.0f,
              { 956.0f, 800.0f }, 400.0f, 1),
          m_fullscreenButton("WINDOWED", sf::FloatRect({ 928.0f, 28.0f }, { 152.0f, 40.0f })),
          m_motionButton("Start camera", sf::FloatRect({ 1092.0f, 28.0f }, { 152.0f, 40.0f })),
          m_resetButton("Reset values", sf::FloatRect({ 1256.0f, 28.0f }, { 152.0f, 40.0f })),
          m_originalDebugButton("DEBUG OFF", SceneRenderer::debugButtonBounds(leftPanelBounds())),
          m_glassDebugButton("DEBUG OFF", SceneRenderer::debugButtonBounds(rightPanelBounds())),
          m_originalTexture(sf::Vector2u{
              RefractionModel::ImageWidth, RefractionModel::ImageHeight }),
          m_refractedTexture(sf::Vector2u{
              RefractionModel::ImageWidth, RefractionModel::ImageHeight })
    {
        m_window.setFramerateLimit(60);
        m_window.setKeyRepeatEnabled(false);
        updateView();
        m_originalTexture.setSmooth(true);
        m_refractedTexture.setSmooth(true);

        m_cameraAnimationBase = m_cameraHeightSlider.getValue();
        syncModel();
    }

    App::~App() = default;

    int App::run()
    {
        if (!loadFont())
        {
            std::cerr << "Cannot load Arial, Segoe UI or Tahoma from C:/Windows/Fonts.\n";
            return 1;
        }

        while (m_window.isOpen())
        {
            processEvents();
            if (!m_window.isOpen())
                break;

            const float deltaTime = m_clock.restart().asSeconds();
            update(std::min(deltaTime, 0.05f));
            render();
        }
        return 0;
    }

    bool App::loadFont()
    {
        const std::vector<std::filesystem::path> candidates = {
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/tahoma.ttf"
        };

        for (const auto& candidate : candidates)
        {
            if (std::filesystem::exists(candidate) && m_font.openFromFile(candidate))
                return true;
        }
        return false;
    }

    void App::processEvents()
    {
        while (const auto event = m_window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                m_window.close();
                break;
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->code == sf::Keyboard::Key::F11)
                    toggleFullscreen();
                else if (keyPressed->code == sf::Keyboard::Key::Escape)
                {
                    if (m_isFullscreen)
                        toggleFullscreen();
                    else
                        m_window.close();
                }
                else if (keyPressed->code == sf::Keyboard::Key::D)
                {
                    const bool enableDebug = !(m_originalDebug && m_glassDebug);
                    m_originalDebug = enableDebug;
                    m_glassDebug = enableDebug;
                    m_originalDebugButton.setLabel(m_originalDebug ? "DEBUG ON" : "DEBUG OFF");
                    m_glassDebugButton.setLabel(m_glassDebug ? "DEBUG ON" : "DEBUG OFF");
                }
                else if (keyPressed->code == sf::Keyboard::Key::Space)
                {
                    m_autoCamera = !m_autoCamera;
                    m_cameraAnimationBase = m_cameraHeightSlider.getValue();
                    if (m_autoCamera)
                    {
                        m_animationClock.restart();
                        m_cameraRefreshClock.restart();
                    }
                    m_motionButton.setLabel(m_autoCamera ? "Pause camera" : "Start camera");
                }
                else if (keyPressed->code == sf::Keyboard::Key::R)
                {
                    resetParameters();
                }
            }
            else if (event->is<sf::Event::Resized>())
            {
                updateView();
            }
            else if (const auto* mousePressed = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mousePressed->button == sf::Mouse::Button::Left)
                {
                    handleMousePressed(m_window.mapPixelToCoords(mousePressed->position, m_canvasView));
                }
            }
            else if (const auto* mouseMoved = event->getIf<sf::Event::MouseMoved>())
            {
                handleMouseMoved(m_window.mapPixelToCoords(mouseMoved->position, m_canvasView));
            }
            else if (event->is<sf::Event::MouseButtonReleased>())
            {
                handleMouseReleased();
            }
        }
    }

    void App::handleMousePressed(sf::Vector2f point)
    {
        if (m_fullscreenButton.contains(point))
        {
            toggleFullscreen();
            return;
        }

        if (m_motionButton.contains(point))
        {
            m_autoCamera = !m_autoCamera;
            m_cameraAnimationBase = m_cameraHeightSlider.getValue();
            if (m_autoCamera)
            {
                m_animationClock.restart();
                m_cameraRefreshClock.restart();
            }
            m_motionButton.setLabel(m_autoCamera ? "Pause camera" : "Start camera");
            return;
        }

        if (m_resetButton.contains(point))
        {
            resetParameters();
            return;
        }

        if (m_originalDebugButton.contains(point))
        {
            m_originalDebug = !m_originalDebug;
            m_originalDebugButton.setLabel(m_originalDebug ? "DEBUG ON" : "DEBUG OFF");
            return;
        }

        if (m_glassDebugButton.contains(point))
        {
            m_glassDebug = !m_glassDebug;
            m_glassDebugButton.setLabel(m_glassDebug ? "DEBUG ON" : "DEBUG OFF");
            return;
        }

        Slider* sliders[] = {
            &m_thicknessSlider, &m_indexSlider, &m_cameraHeightSlider,
            &m_cameraDistanceSlider, &m_gridDistanceSlider, &m_cameraTiltSlider
        };

        for (Slider* slider : sliders)
        {
            if (slider->hitTest(point))
            {
                if (slider == &m_cameraHeightSlider)
                    stopCameraAnimation();
                slider->setDragging(true);
                slider->setFromMouseX(point.x);
                syncModel();
                return;
            }
        }
    }

    void App::handleMouseMoved(sf::Vector2f point)
    {
        Slider* sliders[] = {
            &m_thicknessSlider, &m_indexSlider, &m_cameraHeightSlider,
            &m_cameraDistanceSlider, &m_gridDistanceSlider, &m_cameraTiltSlider
        };

        for (Slider* slider : sliders)
        {
            if (slider->isDragging())
            {
                if (slider == &m_cameraHeightSlider)
                    stopCameraAnimation();
                slider->setFromMouseX(point.x);
                syncModel();
                return;
            }
        }
    }

    void App::handleMouseReleased()
    {
        m_thicknessSlider.setDragging(false);
        m_indexSlider.setDragging(false);
        m_cameraHeightSlider.setDragging(false);
        m_cameraDistanceSlider.setDragging(false);
        m_gridDistanceSlider.setDragging(false);
        m_cameraTiltSlider.setDragging(false);
    }

    void App::toggleFullscreen()
    {
        if (m_isFullscreen)
        {
            m_window.create(sf::VideoMode({ WindowWidth, WindowHeight }), WindowTitle,
                sf::Style::Default, sf::State::Windowed);
            m_isFullscreen = false;
            m_window.setMinimumSize(sf::Vector2u{ 1160u, 805u });

            const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
            const int x = static_cast<int>((desktop.size.x > WindowWidth)
                ? (desktop.size.x - WindowWidth) / 2u : 0u);
            const int y = static_cast<int>((desktop.size.y > WindowHeight)
                ? (desktop.size.y - WindowHeight) / 2u : 0u);
            m_window.setPosition({ x, y });
        }
        else
        {
            m_window.create(sf::VideoMode::getDesktopMode(), WindowTitle, sf::State::Fullscreen);
            m_isFullscreen = true;
        }

        m_window.setFramerateLimit(60);
        m_window.setKeyRepeatEnabled(false);
        m_fullscreenButton.setLabel(m_isFullscreen ? "WINDOWED" : "FULLSCREEN");
        updateView();
    }

    void App::updateView()
    {
        const sf::Vector2u windowSize = m_window.getSize();
        if (windowSize.x == 0u || windowSize.y == 0u)
            return;

        const float windowAspect = static_cast<float>(windowSize.x) /
            static_cast<float>(windowSize.y);
        const float designAspect = static_cast<float>(WindowWidth) /
            static_cast<float>(WindowHeight);

        float viewWidth = static_cast<float>(WindowWidth);
        float viewHeight = static_cast<float>(WindowHeight);
        if (windowAspect > designAspect)
            viewWidth = viewHeight * windowAspect;
        else
            viewHeight = viewWidth / windowAspect;

        m_canvasView.setSize({ viewWidth, viewHeight });
        m_canvasView.setCenter({ static_cast<float>(WindowWidth) * 0.5f,
            static_cast<float>(WindowHeight) * 0.5f });
        m_canvasView.setViewport(sf::FloatRect({ 0.0f, 0.0f }, { 1.0f, 1.0f }));
        m_window.setView(m_canvasView);
    }

    void App::stopCameraAnimation()
    {
        m_autoCamera = false;
        m_motionButton.setLabel("Start camera");
    }

    void App::resetParameters()
    {
        stopCameraAnimation();
        m_originalDebug = false;
        m_glassDebug = false;
        m_originalDebugButton.setLabel("DEBUG OFF");
        m_glassDebugButton.setLabel("DEBUG OFF");

        m_thicknessSlider.setValue(1.50f);
        m_indexSlider.setValue(1.50f);
        m_cameraHeightSlider.setValue(-3.20f);
        m_cameraDistanceSlider.setValue(2.80f);
        m_gridDistanceSlider.setValue(2.40f);
        m_cameraTiltSlider.setValue(0.0f);
        m_cameraAnimationBase = -3.20f;
        syncModel();
    }

    void App::syncModel()
    {
        m_parameters.thickness = m_thicknessSlider.getValue();
        m_parameters.refractiveIndex = m_indexSlider.getValue();
        m_parameters.cameraY = m_cameraHeightSlider.getValue();
        m_parameters.cameraToPlate = m_cameraDistanceSlider.getValue();
        m_parameters.plateToBackground = m_gridDistanceSlider.getValue();
        m_parameters.cameraTiltDegrees = m_cameraTiltSlider.getValue();

        m_model.setParameters(m_parameters);
        m_parameters = m_model.getParameters();
        m_imagesDirty = true;
    }

    void App::update(float deltaTime)
    {
        (void)deltaTime;

        if (m_autoCamera && m_cameraRefreshClock.getElapsedTime().asSeconds() >= 0.02f)
        {
            const float t = m_animationClock.getElapsedTime().asSeconds();
            m_cameraHeightSlider.setValue(m_cameraAnimationBase + 2.f * std::sin(t * 0.75f));
            syncModel();
            m_cameraRefreshClock.restart();
        }
        if (m_imagesDirty)
        {
            std::vector<std::uint8_t> originalPixels;
            std::vector<std::uint8_t> refractedPixels;

            m_model.renderImage(false, originalPixels);
            m_model.renderImage(true, refractedPixels);

            if (!originalPixels.empty() && !refractedPixels.empty())
            {
                m_originalTexture.update(originalPixels.data());
                m_refractedTexture.update(refractedPixels.data());
            }

            m_imagesDirty = false;
        }
    }

    void App::render()
    {
        m_window.clear(Background);
        drawHeader();
        drawComparisonViews();
        drawControls();
        drawFooter();
        m_window.display();
    }

    void App::drawHeader()
    {
        drawText(m_window, m_font, "OPTICS LAB / 01", 13,
            { 30.0f, 17.0f }, Cyan, true);
        drawText(m_window, m_font, "Refraction through a plane-parallel glass plate", 24,
            { 30.0f, 36.0f }, White, true);
        drawText(m_window, m_font,
            "SAME CAMERA + SAME GRID  |  COMPARE THE SCENE WITH AND WITHOUT GLASS",
            11, { 31.0f, 69.0f }, Muted);

        m_fullscreenButton.draw(m_window, m_font, m_isFullscreen, true);
        m_motionButton.draw(m_window, m_font, m_autoCamera, true);
        m_resetButton.draw(m_window, m_font, false, false);
    }

    void App::drawComparisonViews()
    {
        const RayInfo ray = m_model.traceCentralRay();
        SceneRenderer::drawCase(m_window, m_font, m_originalTexture,
            leftPanelBounds(), "01  /  WITHOUT GLASS",
            "Reference view: light travels through air only",
            false, m_originalDebug, m_parameters, ray, m_originalDebugButton);
        SceneRenderer::drawCase(m_window, m_font, m_refractedTexture,
            rightPanelBounds(), "02  /  THROUGH GLASS",
            "The same calibration grid viewed through a glass plate",
            true, m_glassDebug, m_parameters, ray, m_glassDebugButton);
        SceneRenderer::drawDivider(m_window, 720.0f, 96.0f, 604.0f);
    }

    void App::drawControls()
    {
        drawPanel(m_window, sf::FloatRect({ 24.0f, 620.0f }, { 1392.0f, 310.0f }),
            sf::Color(24, 35, 45), sf::Color(57, 75, 88));
        drawText(m_window, m_font, "SIMULATION PARAMETERS", 13,
            { 44.0f, 636.0f }, Cyan, true);
        drawText(m_window, m_font,
            "All six controls are used by the ray model; change one value and compare both panels.",
            11, { 44.0f, 656.0f }, Muted);

        m_thicknessSlider.draw(m_window, m_font);
        m_indexSlider.draw(m_window, m_font);
        m_cameraHeightSlider.draw(m_window, m_font);
        m_cameraDistanceSlider.draw(m_window, m_font);
        m_gridDistanceSlider.draw(m_window, m_font);
        m_cameraTiltSlider.draw(m_window, m_font);
    }

    void App::drawFooter()
    {
        drawText(m_window, m_font,
            "F11: toggle fullscreen     D: toggle DEBUG in both views     SPACE: animate camera     R: reset     ESC: leave fullscreen / close",
            11, { 30.0f, 950.0f }, Muted);
        drawText(m_window, m_font,
            "Debug is controlled independently inside each view. Side elevation shows the camera, plate, grid and central ray.",
            11, { 30.0f, 970.0f }, Muted);
    }
}
