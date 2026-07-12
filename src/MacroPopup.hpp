#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>

#include <filesystem>
#include <vector>

// Simple popup that lists macro files in the mod config folder and lets the
// player load one, open the folder, or disable the overlay.
class MacroPopup : public geode::Popup {
protected:
    geode::ScrollLayer* m_scroll = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;
    std::vector<std::filesystem::path> m_paths;

    bool init();
    void refreshList();
    void updateStatus();

    void onSelectMacro(cocos2d::CCObject* sender);
    void onOpenFolder(cocos2d::CCObject* sender);
    void onRefresh(cocos2d::CCObject* sender);
    void onClearMacro(cocos2d::CCObject* sender);

public:
    static MacroPopup* create();
};
