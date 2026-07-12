#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>

#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/binding/GJGameLevel.hpp>

#include "Manager.hpp"
#include "RhythmNode.hpp"
#include "MacroPopup.hpp"

using namespace geode::prelude;

// Loads the macro that was selected last time, so it persists across sessions.
static void loadSavedMacro() {
    auto saved = Mod::get()->getSavedValue<std::string>("last-macro", "");
    if (saved.empty()) return;
    if (Manager::get().isLoaded()) return;

    std::filesystem::path path(saved);
    std::error_code ec;
    if (std::filesystem::exists(path, ec)) {
        Manager::get().loadFromFile(path);
    }
}

// Attach the overlay to the PlayLayer once the level is set up.
class $modify(RLPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        loadSavedMacro();

        if (auto node = RhythmNode::create(this)) {
            this->addChild(node);
        }
        return true;
    }
};

// Drive the overlay from postUpdate so it is always aligned to the physics
// step. This is what keeps it perfectly in sync even with Click Between Frames,
// since m_gameState.m_levelTime is advanced by the physics loop, not the render
// loop.
class $modify(RLBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        if (auto node = RhythmNode::s_current) {
            // Only report input while the overlay's PlayLayer is the active layer.
            // Upcasting the stored PlayLayer to GJBaseGameLayer is always safe.
            if (node->getPlayLayer() &&
                static_cast<GJBaseGameLayer*>(node->getPlayLayer()) == this) {
                node->onPlayerInput(down, button, isPlayer1);
            }
        }
    }
};

// Add a "Rhythm Love" button to the pause menu so players can pick a macro
// without leaving the level.
class $modify(RLPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto menu = CCMenu::create();
        menu->setID("rhythm-love-menu"_spr);
        this->addChild(menu);

        auto spr = ButtonSprite::create("Rhythm", 60, true, "bigFont.fnt", "GJ_button_04.png", 24.f, 0.5f);
        spr->setScale(0.7f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(RLPauseLayer::onRhythmLove));
        menu->addChild(btn);

        // Bottom-center of the screen, above the standard pause buttons.
        menu->setPosition({ winSize.width / 2.f, 30.f });
    }

    void onRhythmLove(CCObject*) {
        MacroPopup::create()->show();
    }
};

$on_mod(Loaded) {
    // Attempt an early load so the overlay is ready as soon as a level opens.
    loadSavedMacro();
}
