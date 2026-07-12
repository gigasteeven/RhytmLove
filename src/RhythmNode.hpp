#pragma once

#include <Geode/Geode.hpp>

class PlayLayer;
class PlayerObject;

// Overlay node that draws the scrolling tap-lines and the timing feedback text.
class RhythmNode : public cocos2d::CCNode {
protected:
    PlayLayer* m_playLayer = nullptr;
    cocos2d::CCDrawNode* m_draw = nullptr;
    cocos2d::CCLabelBMFont* m_timingLabel = nullptr;
    float m_labelTimer = 0.f;

    bool init(PlayLayer* playLayer);
    void onExit() override;

    bool isHiddenForGamemode(PlayerObject* player) const;

public:
    // There is only ever one active PlayLayer, so we track the live node
    // so input hooks can report timing to it.
    static RhythmNode* s_current;

    static RhythmNode* create(PlayLayer* playLayer);

    PlayLayer* getPlayLayer() const { return m_playLayer; }

    void update(float dt) override;

    // Called from the input hook when the real player taps.
    void onPlayerInput(bool down, int button, bool isPlayer1);

    void showTiming(double deviationMs);
};
