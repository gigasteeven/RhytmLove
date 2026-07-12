#include "MacroPopup.hpp"
#include "Manager.hpp"

using namespace geode::prelude;

static constexpr float POPUP_W = 400.f;
static constexpr float POPUP_H = 280.f;
static constexpr float SCROLL_W = 340.f;
static constexpr float SCROLL_H = 150.f;

MacroPopup* MacroPopup::create() {
    auto ret = new MacroPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool MacroPopup::init() {
    if (!Popup::init(POPUP_W, POPUP_H)) return false;

    this->setTitle("Rhythm Love Macros");

    // Status line showing the currently loaded macro.
    m_statusLabel = CCLabelBMFont::create("", "bigFont.fnt");
    m_statusLabel->setScale(0.4f);
    m_mainLayer->addChild(m_statusLabel);
    m_statusLabel->setPosition({ POPUP_W / 2.f, POPUP_H - 42.f });

    // Background border for the scroll list.
    auto border = CCScale9Sprite::create("square02_small.png");
    border->setContentSize({ SCROLL_W, SCROLL_H });
    border->setOpacity(60);
    border->setPosition({ POPUP_W / 2.f, POPUP_H / 2.f - 12.f });
    m_mainLayer->addChild(border);

    m_scroll = ScrollLayer::create({ SCROLL_W, SCROLL_H });
    m_scroll->setPosition({ (POPUP_W - SCROLL_W) / 2.f, (POPUP_H - SCROLL_H) / 2.f - 12.f });
    m_scroll->m_contentLayer->setLayout(
        ColumnLayout::create()
            ->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)
            ->setAutoGrowAxis(SCROLL_H)
            ->setGap(3.f)
    );
    m_mainLayer->addChild(m_scroll);

    // Bottom buttons.
    auto folderSpr = ButtonSprite::create("Open Folder", 110, true, "bigFont.fnt", "GJ_button_05.png", 26.f, 0.5f);
    auto folderBtn = CCMenuItemSpriteExtra::create(folderSpr, this, menu_selector(MacroPopup::onOpenFolder));
    folderBtn->setPosition({ POPUP_W / 2.f - 100.f, 28.f });
    m_buttonMenu->addChild(folderBtn);

    auto refreshSpr = ButtonSprite::create("Refresh", 80, true, "bigFont.fnt", "GJ_button_05.png", 26.f, 0.5f);
    auto refreshBtn = CCMenuItemSpriteExtra::create(refreshSpr, this, menu_selector(MacroPopup::onRefresh));
    refreshBtn->setPosition({ POPUP_W / 2.f, 28.f });
    m_buttonMenu->addChild(refreshBtn);

    auto clearSpr = ButtonSprite::create("Disable", 80, true, "bigFont.fnt", "GJ_button_06.png", 26.f, 0.5f);
    auto clearBtn = CCMenuItemSpriteExtra::create(clearSpr, this, menu_selector(MacroPopup::onClearMacro));
    clearBtn->setPosition({ POPUP_W / 2.f + 100.f, 28.f });
    m_buttonMenu->addChild(clearBtn);

    this->refreshList();
    this->updateStatus();

    return true;
}

void MacroPopup::updateStatus() {
    if (!m_statusLabel) return;
    auto& mgr = Manager::get();
    if (mgr.isLoaded()) {
        m_statusLabel->setString(("Loaded: " + mgr.macroName()).c_str());
        m_statusLabel->setColor({ 120, 255, 150 });
    } else {
        m_statusLabel->setString("No macro loaded");
        m_statusLabel->setColor({ 255, 180, 180 });
    }
}

void MacroPopup::refreshList() {
    m_paths.clear();
    m_scroll->m_contentLayer->removeAllChildren();

    auto dir = Mod::get()->getConfigDir();

    std::error_code ec;
    if (std::filesystem::exists(dir, ec)) {
        for (auto const& entry : std::filesystem::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file()) continue;
            auto ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (ext == ".gdr" || ext == ".json") {
                m_paths.push_back(entry.path());
            }
        }
    }

    std::sort(m_paths.begin(), m_paths.end());

    if (m_paths.empty()) {
        auto empty = CCLabelBMFont::create("No macros found.\nUse \"Open Folder\" and drop .gdr / .json files there.", "chatFont.fnt");
        empty->setScale(0.6f);
        empty->setAlignment(kCCTextAlignmentCenter);
        empty->setContentSize({ SCROLL_W - 20.f, 0.f });
        auto holder = CCNode::create();
        holder->setContentSize({ SCROLL_W, 60.f });
        empty->setPosition({ SCROLL_W / 2.f, 30.f });
        holder->addChild(empty);
        m_scroll->m_contentLayer->addChild(holder);
    } else {
        for (size_t i = 0; i < m_paths.size(); i++) {
            auto row = CCMenu::create();
            row->setContentSize({ SCROLL_W, 30.f });

            auto spr = ButtonSprite::create(
                m_paths[i].filename().string().c_str(),
                static_cast<int>(SCROLL_W - 20.f), true, "bigFont.fnt", "GJ_button_04.png", 26.f, 0.5f
            );
            auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MacroPopup::onSelectMacro));
            item->setTag(static_cast<int>(i));
            item->setPosition({ SCROLL_W / 2.f, 15.f });
            row->addChild(item);

            m_scroll->m_contentLayer->addChild(row);
        }
    }

    m_scroll->m_contentLayer->updateLayout();
    m_scroll->scrollToTop();
}

void MacroPopup::onSelectMacro(CCObject* sender) {
    int idx = sender->getTag();
    if (idx < 0 || idx >= static_cast<int>(m_paths.size())) return;

    auto& path = m_paths[idx];
    if (Manager::get().loadFromFile(path)) {
        Mod::get()->setSavedValue<std::string>("last-macro", path.string());
        Notification::create("Macro loaded", NotificationIcon::Success)->show();
    } else {
        Notification::create("Failed to load macro", NotificationIcon::Error)->show();
    }
    this->updateStatus();
}

void MacroPopup::onOpenFolder(CCObject*) {
    utils::file::openFolder(Mod::get()->getConfigDir());
}

void MacroPopup::onRefresh(CCObject*) {
    this->refreshList();
    this->updateStatus();
}

void MacroPopup::onClearMacro(CCObject*) {
    Manager::get().clear();
    Mod::get()->setSavedValue<std::string>("last-macro", std::string(""));
    this->updateStatus();
}
