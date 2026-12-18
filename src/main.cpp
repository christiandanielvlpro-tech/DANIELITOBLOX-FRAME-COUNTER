#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

using namespace geode::prelude;

namespace {

struct ColorWindowState {
    double secondsRemaining = 0.0;
    uint64_t lastFrames = 0;
    bool hasClick = false;
    bool active = false;
    ccColor3B color = {255, 255, 255};
    std::string tag = "Sin click";
};

static ColorWindowState g_state;

static std::string formatFramesText(uint64_t frames) {
    return std::to_string(frames) + " Frames";
}

static std::string formatShortFrames(uint64_t frames) {
    return std::to_string(frames) + "f";
}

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
        outTag = formatFramesText(frames);
        return {255, 225, 40}; // Amarillo
    }
    if (frames == 5) {
        outTag = "5 Frames";
        return {60, 235, 90}; // Verde
    }
    if (frames == 6 || frames == 7) {
        outTag = formatFramesText(frames);
        return {65, 165, 255}; // Azul
    }
    if (frames == 8 || frames == 9) {
        outTag = formatFramesText(frames);
        return {175, 85, 255}; // Morado
    }

    outTag = formatFramesText(frames);
    return {230, 230, 230};
}

static uint64_t secondsToFramesAtFps(double seconds, int fps) {
    if (seconds <= 0.0 || fps <= 0) {
        return 0;
    }
    return static_cast<uint64_t>(std::ceil(seconds * static_cast<double>(fps)));
}

static int getTargetFps() {
    auto mod = Mod::get();
    if (mod && mod->hasSetting("target-fps")) {
        return std::max<int64_t>(1, mod->getSettingValue<int64_t>("target-fps"));
    }
    return 60;
}

} // namespace

class $modify(ColorClickGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (down && g_state.active) {
            int fps = getTargetFps();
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

        m_fields->m_targetFps = getTargetFps();
        g_state.active = true;
        g_state.hasClick = false;
        g_state.lastFrames = 0;
        g_state.secondsRemaining = 0.0;
        g_state.color = {255, 255, 255};
        g_state.tag = "Sin click";

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto label = CCLabelBMFont::create("0f", "bigFont.fnt");
        if (label) {
            label->setScale(0.55f);
            label->setPosition({winSize.width * 0.5f, winSize.height - 42.0f});
            label->setColor(g_state.color);
            label->setID("danielitoblox-frame-counter"_spr);
            this->addChild(label, 100);
            m_fields->m_label = label;
        }

        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (!m_fields->m_label) {
            return;
        }

        double safeDt = std::max(0.0001, static_cast<double>(dt));
        g_state.secondsRemaining = safeDt;

        int fps = getTargetFps();
        uint64_t displayFrames = g_state.hasClick
            ? g_state.lastFrames
            : secondsToFramesAtFps(safeDt, fps);

        if (displayFrames < 1) {
            displayFrames = 1;
        }
        if (displayFrames > 9) {
            displayFrames = 9;
        }

        std::string ignoredTag;
        ccColor3B newColor = colorForFrames(displayFrames, ignoredTag);

        m_fields->m_label->setString(formatShortFrames(displayFrames).c_str());
        m_fields->m_label->setColor(newColor);
    }

    void onQuit() {
        g_state.active = false;
        PlayLayer::onQuit();
    }
};
