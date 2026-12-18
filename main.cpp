#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <fmt/format.h>
#include <cmath>

using namespace geode::prelude;

struct ColorWindowState {
    double secondsRemaining = 0.0;
    uint64_t lastFrames = 0;
    bool hasClick = false;
    bool active = false;
    ccColor3B color = {255, 255, 255};
    std::string tag = "Sin click";
};

static ColorWindowState g_state;

static ccColor3B colorForFrames(uint64_t frames, std::string& outTag) {
    if (frames == 1) {
        outTag = "Frame Perfect (1f)";
        return {255, 50, 50}; // Rojo
    }
    if (frames == 2) {
        outTag = "2 Frames";
        return {255, 140, 0}; // Naranja
    }
    if (frames == 3 || frames == 4) {
        outTag = fmt::format("{} Frames", frames);
        return {255, 225, 40}; // Amarillo
    }
    if (frames == 5) {
        outTag = "5 Frames";
        return {60, 235, 90}; // Verde
    }
    if (frames == 6 || frames == 7) {
        outTag = fmt::format("{} Frames", frames);
        return {65, 165, 255}; // Azul
    }
    if (frames == 8 || frames == 9) {
        outTag = fmt::format("{} Frames", frames);
        return {175, 85, 255}; // Morado
    }

    outTag = fmt::format("{} Frames", frames);
    return {230, 230, 230}; // Blanco/gris para otros valores
}

static uint64_t secondsToFramesAtFps(double seconds, int fps) {
    if (seconds <= 0.0 || fps <= 0) return 0;
    return static_cast<uint64_t>(std::ceil(seconds * static_cast<double>(fps)));
}

class $modify(ColorClickGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (down && g_state.active) {
            int fps = static_cast<int>(Mod::get()->getSettingValue<int64_t>("target-fps"));
            uint64_t frames = secondsToFramesAtFps(g_state.secondsRemaining, fps);
            g_state.lastFrames = frames;
            g_state.hasClick = true;
            g_state.color = colorForFrames(frames, g_state.tag);
        }
    }
};

class $modify(ColorClickPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_label = nullptr;
        bool m_enabled = true;
        int m_targetFps = 60;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto mod = Mod::get();
        m_fields->m_enabled = mod->getSettingValue<bool>("enabled");
        m_fields->m_targetFps = static_cast<int>(mod->getSettingValue<int64_t>("target-fps"));

        if (!m_fields->m_enabled) {
            g_state.active = false;
            return true;
        }

        g_state.active = true;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        float scale = static_cast<float>(mod->getSettingValue<double>("font-scale"));
        int opacity = static_cast<int>(mod->getSettingValue<int64_t>("opacity"));

        auto label = CCLabelBMFont::create("Click: --", "chatFont.fnt");
        label->setID("color-click-window-label"_spr);
        label->setAnchorPoint({0.0f, 1.0f});
        label->setPosition({10.0f, winSize.height - 10.0f});
        label->setScale(scale);
        label->setOpacity(static_cast<GLubyte>(opacity));
        label->setZOrder(999);

        if (m_uiLayer) {
            m_uiLayer->addChild(label);
        } else {
            this->addChild(label);
        }

        m_fields->m_label = label;
        updateLabel();

        return true;
    }

    double estimateRemainingSeconds() {
        if (!m_levelLength || m_levelLength <= 0.0f) return 0.0;
        double currentPos = static_cast<double>(this->getCurrentPercent()) / 100.0 * static_cast<double>(m_levelLength);
        double rem = static_cast<double>(m_levelLength) - currentPos;
        return rem > 0.0 ? rem : 0.0;
    }

    void updateLabel() {
        if (!m_fields->m_label) return;

        m_fields->m_targetFps = static_cast<int>(Mod::get()->getSettingValue<int64_t>("target-fps"));
        g_state.secondsRemaining = estimateRemainingSeconds();

        if (!g_state.hasClick) {
            m_fields->m_label->setString("Click: esperando...");
            m_fields->m_label->setColor({255, 255, 255});
            return;
        }

        std::string text = fmt::format("{} (@{}fps)", g_state.tag, m_fields->m_targetFps);
        m_fields->m_label->setString(text.c_str());
        m_fields->m_label->setColor(g_state.color);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_fields->m_enabled || !m_fields->m_label) return;

        if (!m_isPaused && !m_hasCompletedLevel) {
            updateLabel();
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        g_state.secondsRemaining = estimateRemainingSeconds();
        updateLabel();
    }
};
