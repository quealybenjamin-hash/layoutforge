#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Notification.hpp>

#include "Generator.hpp"

using namespace geode::prelude;

class $modify(ForgeEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) {
            return false;
        }

        auto winSize = CCDirector::get()->getWinSize();

        // Verified overload in GD 2.2091: create(caption, font, texture, scale)
        auto sprite = ButtonSprite::create("FORGE", "goldFont.fnt", "GJ_button_01.png", 0.8f);
        if (!sprite) {
            log::error("LayoutForge: could not build the button sprite");
            return true;
        }

        auto item = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(ForgeEditorUI::onGenerate)
        );
        item->setID("forge-button"_spr);

        auto menu = CCMenu::create();
        menu->addChild(item);
        menu->setPosition({winSize.width - 52.f, winSize.height - 96.f});
        menu->setID("forge-menu"_spr);
        this->addChild(menu, 100);

        return true;
    }

    void onGenerate(CCObject*) {
        if (!m_editorLayer) {
            FLAlertLayer::create("LayoutForge", "Open a level in the editor first.", "OK")->show();
            return;
        }

        deselectAll();

        layoutforge::Options options;
        auto mod = Mod::get();
        options.length = mod->getSettingValue<int>("length");
        options.difficulty = mod->getSettingValue<std::string>("difficulty");
        options.theme = mod->getSettingValue<std::string>("theme");
        options.decorate = mod->getSettingValue<bool>("decorate");
        options.obstacles = mod->getSettingValue<bool>("obstacles");
        options.seed = mod->getSettingValue<int>("seed");

        std::string error;
        auto result = layoutforge::generate(m_editorLayer, options, error);
        if (!result) {
            FLAlertLayer::create("LayoutForge", error, "OK")->show();
            return;
        }

        auto stats = *result;
        int total = stats.blocks + stats.hazards + stats.deco;
        std::string message = "Built " + std::to_string(total) + " objects. Seed " + std::to_string(stats.seed);

        if (auto notification = Notification::create(message.c_str(), NotificationIcon::Success, 2.f)) {
            notification->show();
        }
    }
};
