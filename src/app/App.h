#pragma once

#include "../model/RefractionModel.h"
#include "../render/SceneRenderer.h"
#include "../ui/Ui.h"

#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>


namespace optics
{
    class App
    {
    public:
        App();
        ~App();
        App(const App&) = delete;
        App& operator=(const App&) = delete;
        int run();

    private:
        void processEvents();
        void update(float deltaTime);
        void render();
        void resetParameters();
        void syncModel();

        void drawHeader();
        void drawComparisonViews();
        void drawControls();
        void drawFooter();

        bool loadFont();
        void handleMousePressed(sf::Vector2f point);
        void handleMouseMoved(sf::Vector2f point);
        void handleMouseReleased();
        void stopCameraAnimation();
        void toggleFullscreen();
        void updateView();

        sf::RenderWindow m_window;
        sf::View m_canvasView;
        sf::Font m_font;
        sf::Clock m_clock;
        sf::Clock m_animationClock;
        sf::Clock m_cameraRefreshClock;

        RefractionModel m_model;
        Parameters m_parameters;

        Slider m_thicknessSlider;
        Slider m_indexSlider;
        Slider m_cameraHeightSlider;
        Slider m_cameraDistanceSlider;
        Slider m_gridDistanceSlider;
        Slider m_cameraTiltSlider;

        Button m_fullscreenButton;
        Button m_motionButton;
        Button m_resetButton;
        Button m_originalDebugButton;
        Button m_glassDebugButton;

        sf::Texture m_originalTexture;
        sf::Texture m_refractedTexture;
        bool m_isFullscreen = true;
        bool m_originalDebug = false;
        bool m_glassDebug = false;
        bool m_autoCamera = false;
        bool m_imagesDirty = true;
        float m_cameraAnimationBase = -0.20f;
    };
}
