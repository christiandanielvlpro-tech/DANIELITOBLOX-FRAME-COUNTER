#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <cmath>
#include <string>

using namespace geode::prelude;

namespace {

struct CounterState {
    double lastDt = 0.0166667;
    int lastFrames = 1;
    bool hasClick = false;
    bool active = false;
};

static CounterState g_counter;

static ccColor3B colorForFrames(int frames) {
    if (frames <= 1) return {255, 50, 50};    // Rojo: 1 frame
    if (frames == 2) return {255, 140, 0};   // Naranja: 2 frames
    if (frames <= 4) return {255, 225, 40};  // Amarillo: 3-4 frames
    if (frames == 5) return {60, 235, 90};   // Verde: 5 frames
    if (frames <= 7) return {65, 165, 255};  // Azul: 6-7 frames
    return {175, 85, 255};                   // Morado: 8-9 frames
}

static int calcFrames(double dt) {
    auto mod = Mod::get();
    int fps = 60;
    if (mod && mod->hasSetting("target-fps")) {
        fps = static_cast<int>(std::max<int64_t>(1, mod->getSettingValue<int64_t>("target-fps")));
    }
    double safeDt = std::max(0.0001, dt);
    int frames = static_cast<int>(std::ceil(safeDt * static_cast<double>(fps)));
    return std::clamp(frames, 1, 9);
}

} // namespace

class $modify(FrameWindowGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (down && g_counter.active) {
            g_counter.lastFrames = calcFrames(g_counter.lastDt);
            g_counter.hasClick = true;
        }
    }
};

class $modify(FrameWindowPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_label = nullptr;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        g_counter.active = true;
        g_counter.hasClick = false;
        g_counter.lastFrames = 1;
        g_counter.lastDt = 0.0166667;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto label = CCLabelBMFont::create("1f", "bigFont.fnt");
        if (label) {
            label->setScale(0.55f);
            label->setPosition({winSize.width * 0.5f, winSize.height - 42.0f});
            label->setColor(colorForFrames(1));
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

        g_counter.lastDt = static_cast<double>(dt);
        int shown = g_counter.hasClick ? g_counter.lastFrames : calcFrames(g_counter.lastDt);
        shown = std::clamp(shown, 1, 9);

        std::string text = std::to_string(shown) + "f";
        m_fields->m_label->setString(text.c_str());
        m_fields->m_label->setColor(colorForFrames(shown));
    }

    void onQuit() {
        g_counter.active = false;
        PlayLayer::onQuit();
    }
};
