#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <cmath>
#include <string>

using namespace geode::prelude;

namespace {

cocos2d::ccColor3B colorForWindow(int frames) {
    if (frames <= 1) return {255, 65, 65};    // Rojo: 1 frame (Frame Perfect)
    if (frames == 2) return {255, 140, 40};   // Naranja: 2 frames
    if (frames <= 4) return {255, 225, 60};   // Amarillo: 3-4 frames
    if (frames == 5) return {70, 235, 110};   // Verde: 5 frames
    if (frames <= 7) return {70, 175, 255};   // Azul: 6-7 frames
    return {185, 95, 255};                    // Morado: 8-9+ frames
}

} // namespace

class $modify(FrameCounterPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* m_counterLabel = nullptr;
        int m_lastWindow = 0;
        double m_lastTickAccum = 0.0;
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto label = CCLabelBMFont::create("0f", "bigFont.fnt");
        if (label) {
            label->setScale(0.55f);
            label->setPosition({winSize.width * 0.5f, winSize.height - 42.0f});
            label->setColor(colorForWindow(8));
            label->setID("danielitoblox-frame-counter"_spr);
            this->addChild(label, 100);
            m_fields->m_counterLabel = label;
        }

        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        if (!m_fields->m_counterLabel) {
            return;
        }

        double safeDt = std::max(0.0001, static_cast<double>(dt));
        // Aproximacion de ventana de frames segun el ritmo de actualizacion actual
        int estimatedFrames = static_cast<int>(std::clamp(std::round(0.0166667 / safeDt), 1.0, 9.0));

        if (estimatedFrames != m_fields->m_lastWindow) {
            m_fields->m_lastWindow = estimatedFrames;
            m_fields->m_counterLabel->setString(fmt::format("{}f", estimatedFrames).c_str());
            m_fields->m_counterLabel->setColor(colorForWindow(estimatedFrames));
        }
    }
};
