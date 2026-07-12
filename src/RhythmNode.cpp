#include "RhythmNode.hpp"
#include "Manager.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PlayerObject.hpp>
#include <Geode/binding/GJBaseGameLayer.hpp>

#include <cmath>

using namespace geode::prelude;

RhythmNode* RhythmNode::s_current = nullptr;

RhythmNode* RhythmNode::create(PlayLayer* playLayer) {
    auto ret = new RhythmNode();
    if (ret->init(playLayer)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool RhythmNode::init(PlayLayer* playLayer) {
    if (!CCNode::init()) return false;
    m_playLayer = playLayer;

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    this->setContentSize(winSize);
    this->setAnchorPoint({0.f, 0.f});
    this->setPosition({0.f, 0.f});
    this->setZOrder(1000);

    m_draw = CCDrawNode::create();
    this->addChild(m_draw);

    m_timingLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_timingLabel->setVisible(false);
    m_timingLabel->setZOrder(2);
    this->addChild(m_timingLabel);

    s_current = this;

    this->scheduleUpdate();
    return true;
}

void RhythmNode::onExit() {
    if (s_current == this) {
        s_current = nullptr;
    }
    CCNode::onExit();
}

bool RhythmNode::isHiddenForGamemode(PlayerObject* player) const {
    if (!player) return false;
    auto mod = Mod::get();

    if (player->m_isShip && mod->getSettingValue<bool>("hide-ship")) return true;
    if (player->m_isBird && mod->getSettingValue<bool>("hide-ufo")) return true;
    if (player->m_isDart && mod->getSettingValue<bool>("hide-wave")) return true;
    if (player->m_isBall && mod->getSettingValue<bool>("hide-ball")) return true;
    if (player->m_isRobot && mod->getSettingValue<bool>("hide-robot")) return true;
    if (player->m_isSpider && mod->getSettingValue<bool>("hide-spider")) return true;
    if (player->m_isSwing && mod->getSettingValue<bool>("hide-swing")) return true;
    return false;
}

void RhythmNode::update(float dt) {
    if (!m_draw || !m_playLayer) return;
    m_draw->clear();

    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("enabled")) {
        if (m_timingLabel) m_timingLabel->setVisible(false);
        return;
    }

    // Fade out the timing label over time.
    if (m_timingLabel && m_timingLabel->isVisible()) {
        m_labelTimer -= dt;
        if (m_labelTimer <= 0.f) {
            m_timingLabel->setVisible(false);
        } else if (m_labelTimer < 0.25f) {
            m_timingLabel->setOpacity(static_cast<GLubyte>(255.f * (m_labelTimer / 0.25f)));
        }
    }

    auto& mgr = Manager::get();
    if (!mgr.isLoaded()) return;

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    double approach = mod->getSettingValue<double>("approach-time");
    if (approach <= 0.0) approach = 1.0;

    float judgeFrac = static_cast<float>(mod->getSettingValue<double>("judgment-position"));
    float judgeX = winSize.width * judgeFrac;

    int64_t frameOffset = mod->getSettingValue<int64_t>("frame-offset");
    double offsetSec = static_cast<double>(frameOffset) / mgr.framerate();

    // Physics time is the authoritative clock; it stays correct even with CBF.
    double now = m_playLayer->m_gameState.m_levelTime + offsetSec;

    auto lineColor = mod->getSettingValue<ccColor3B>("line-color");
    auto releaseColor = mod->getSettingValue<ccColor3B>("release-color");
    float opacity = static_cast<float>(mod->getSettingValue<double>("line-opacity"));
    float width = static_cast<float>(mod->getSettingValue<double>("line-width"));
    float heightFrac = static_cast<float>(mod->getSettingValue<double>("line-height"));
    bool showReleases = mod->getSettingValue<bool>("show-releases");
    bool includeP2 = mod->getSettingValue<bool>("include-p2");

    float lineH = winSize.height * heightFrac;
    float yBottom = (winSize.height - lineH) / 2.f;
    float yTop = yBottom + lineH;
    float halfW = width / 2.f;

    for (auto const& line : mgr.lines()) {
        if (!line.down && !showReleases) continue;
        if (line.player2 && !includeP2) continue;

        PlayerObject* player = (line.player2 && m_playLayer->m_player2)
            ? m_playLayer->m_player2
            : m_playLayer->m_player1;
        if (isHiddenForGamemode(player)) continue;

        double delta = line.time - now;
        if (delta > approach) continue;   // still too far in the future
        if (delta < -0.15) continue;      // already went past the judgment line

        float x = judgeX + static_cast<float>(delta / approach) * (winSize.width - judgeX);

        ccColor3B c = line.down ? lineColor : releaseColor;
        // Lines that already passed fade out slightly.
        float alpha = opacity;
        if (delta < 0.0) {
            alpha = opacity * static_cast<float>(1.0 + (delta / 0.15));
        }
        if (alpha <= 0.f) continue;

        ccColor4F fill = {
            c.r / 255.f, c.g / 255.f, c.b / 255.f, alpha
        };

        CCPoint verts[4] = {
            { x - halfW, yBottom },
            { x + halfW, yBottom },
            { x + halfW, yTop },
            { x - halfW, yTop }
        };
        m_draw->drawPolygon(verts, 4, fill, 0.f, fill);
    }

    // Judgment line (fixed vertical marker where taps should land).
    if (mod->getSettingValue<bool>("show-judgment-line")) {
        auto jc = mod->getSettingValue<ccColor3B>("judgment-line-color");
        ccColor4F jfill = { jc.r / 255.f, jc.g / 255.f, jc.b / 255.f, 0.9f };
        float jhw = 1.5f;
        CCPoint verts[4] = {
            { judgeX - jhw, 0.f },
            { judgeX + jhw, 0.f },
            { judgeX + jhw, winSize.height },
            { judgeX - jhw, winSize.height }
        };
        m_draw->drawPolygon(verts, 4, jfill, 0.f, jfill);
    }
}

void RhythmNode::onPlayerInput(bool down, int /*button*/, bool isPlayer1) {
    if (!down || !m_playLayer) return;

    auto mod = Mod::get();
    if (!mod->getSettingValue<bool>("enabled")) return;
    if (!mod->getSettingValue<bool>("show-timing-text")) return;

    auto& mgr = Manager::get();
    if (!mgr.isLoaded()) return;

    int64_t frameOffset = mod->getSettingValue<int64_t>("frame-offset");
    double offsetSec = static_cast<double>(frameOffset) / mgr.framerate();
    double now = m_playLayer->m_gameState.m_levelTime + offsetSec;

    bool wantP2 = !isPlayer1;

    double best = 1e9;
    for (auto const& line : mgr.lines()) {
        if (!line.down) continue;
        if (line.player2 != wantP2) continue;
        double d = now - line.time;
        if (std::abs(d) < std::abs(best)) best = d;
    }

    if (best > 1e8) return;
    showTiming(best * 1000.0);
}

void RhythmNode::showTiming(double deviationMs) {
    if (!m_timingLabel) return;

    auto mod = Mod::get();
    double window = mod->getSettingValue<double>("judgment-window");
    std::string mode = mod->getSettingValue<std::string>("timing-text-mode");
    std::string perfect = mod->getSettingValue<std::string>("perfect-text");

    bool isIn = std::abs(deviationMs) <= window;

    std::string text;
    if (mode == "In / Miss only") {
        text = isIn ? perfect : "Miss";
    } else if (mode == "Deviation (ms)") {
        text = fmt::format("{}{} ms", deviationMs >= 0 ? "+" : "", static_cast<int>(std::round(deviationMs)));
    } else { // "Deviation + In"
        if (isIn) {
            text = perfect;
        } else {
            text = fmt::format("{}{} ms", deviationMs >= 0 ? "+" : "", static_cast<int>(std::round(deviationMs)));
        }
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();
    auto textColor = mod->getSettingValue<ccColor3B>("text-color");
    float scale = static_cast<float>(mod->getSettingValue<double>("text-scale"));

    m_timingLabel->setString(text.c_str());
    m_timingLabel->setColor(textColor);
    m_timingLabel->setOpacity(255);
    m_timingLabel->setScale(scale);
    m_timingLabel->setPosition({ winSize.width / 2.f, winSize.height * 0.78f });
    m_timingLabel->setVisible(true);
    m_labelTimer = 0.7f;
}
