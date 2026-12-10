#include <Geode/Geode.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/Popup.hpp>

#include "Generator.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

class $modify(ForgeEditorUI, EditorUI) {
    struct Fields {
        bool building = false;
        std::vector<layoutforge::Chunk> chunks;
        size_t index = 0;
        int total = 0;
        int placed = 0;
        double perTick = 1.0;
        double carry = 0.0;
        layoutforge::Stats stats;
        layoutforge::Mode mode = layoutforge::Mode::Level;
        cocos2d::CCLabelBMFont* label = nullptr;
    };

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

        geode::createQuickPopup(
            "LayoutForge",
            "Build a <cg>layout</c> or a full <cg>level</c>?\n\n"
            "<cy>Layout</c>: the level with no decoration.\n"
            "<cy>Level</c>: the same level, with decoration and triggers.",
            "Layout", "Level",
            [this](FLAlertLayer*, bool level) {
                startBuild(level ? layoutforge::Mode::Level : layoutforge::Mode::Layout);
            }
        );
    }

    void startBuild(layoutforge::Mode mode) {
        auto& fields = m_fields;
        if (fields->building) {
            if (auto note = Notification::create("Still building", NotificationIcon::Warning, 1.5f)) {
                note->show();
            }
            return;
        }
        if (!m_editorLayer) {
            return;
        }

        deselectAll();

        auto mod = Mod::get();
        layoutforge::Options options;
        options.length = mod->getSettingValue<int>("length");
        options.difficulty = mod->getSettingValue<std::string>("difficulty");
        options.theme = mod->getSettingValue<std::string>("theme");
        options.obstacles = mod->getSettingValue<bool>("obstacles");
        options.seed = mod->getSettingValue<int>("seed");
        options.objects = mod->getSettingValue<std::string>("objects");
        options.mode = mode;

        auto built = layoutforge::plan(options);
        if (built.chunks.empty()) {
            FLAlertLayer::create("LayoutForge", "The generator returned an empty level.", "OK")->show();
            return;
        }

        fields->chunks = std::move(built.chunks);
        fields->stats = built.stats;
        fields->mode = mode;
        fields->index = 0;
        fields->placed = 0;
        fields->total = built.stats.blocks + built.stats.hazards
            + built.stats.deco + built.stats.triggers;
        fields->building = true;

        auto winSize = CCDirector::get()->getWinSize();
        auto label = CCLabelBMFont::create("Building layout 0%", "bigFont.fnt");
        label->setScale(0.5f);
        label->setPosition({winSize.width / 2.f, winSize.height - 24.f});
        label->setZOrder(200);
        label->setID("forge-progress"_spr);
        this->addChild(label);
        fields->label = label;

        // Spread the build over a chosen time: at least minTime, at most
        // maxTime. The tick stays at 0.05 s, so the objects per tick change.
        constexpr double TICK = 0.05;
        int minTime = std::max(1, mod->getSettingValue<int>("minTime"));
        int maxTime = std::max(minTime, mod->getSettingValue<int>("maxTime"));
        double target = std::clamp(fields->total * 0.02, (double)minTime, (double)maxTime);
        int ticks = std::max(1, (int)std::lround(target / TICK));
        fields->perTick = (double)fields->total / (double)ticks;
        fields->carry = 0.0;

        this->schedule(schedule_selector(ForgeEditorUI::buildTick), (float)TICK);
    }

    void buildTick(float) {
        auto& fields = m_fields;
        if (!fields->building) {
            this->unschedule(schedule_selector(ForgeEditorUI::buildTick));
            return;
        }
        if (!m_editorLayer) {
            finishBuild();
            return;
        }
        if (fields->index >= fields->chunks.size()) {
            finishBuild();
            return;
        }

        fields->carry += fields->perTick;
        int place = (int)fields->carry;
        if (place > 0) {
            fields->carry -= place;
        }
        int remaining = (int)(fields->chunks.size() - fields->index);
        if (place > remaining) place = remaining;

        std::string stage = "level";
        for (int i = 0; i < place; ++i) {
            auto const& chunk = fields->chunks[fields->index];
            m_editorLayer->createObjectsFromString(chunk.data, false, false);
            stage = chunk.stage;
            fields->placed += chunk.objects;
            fields->index++;
        }

        if (fields->label) {
            int percent = fields->total > 0 ? (fields->placed * 100) / fields->total : 100;
            std::string text = "Building " + stage + " " + std::to_string(percent) + "%";
            fields->label->setString(text.c_str());
        }
    }

    void finishBuild() {
        auto& fields = m_fields;
        fields->building = false;
        this->unschedule(schedule_selector(ForgeEditorUI::buildTick));

        if (fields->label) {
            fields->label->setString("Done");
            fields->label->runAction(CCSequence::create(
                CCDelayTime::create(0.5f),
                CCFadeOut::create(0.4f),
                nullptr
            ));
            fields->label = nullptr;
        }

        if (!m_editorLayer) {
            return;
        }

        auto stats = fields->stats;
        int total = stats.blocks + stats.hazards + stats.deco + stats.triggers;
        std::string message = "Built " + std::to_string(total) + " objects in "
            + std::to_string(stats.sections) + " sections";
        if (fields->mode == layoutforge::Mode::Layout) {
            message += " (layout)";
        } else {
            message += " with " + std::to_string(stats.triggers) + " triggers";
        }
        message += ". Seed " + std::to_string(stats.seed);

        if (auto note = Notification::create(message.c_str(), NotificationIcon::Success, 3.f)) {
            note->show();
        }
    }
};
