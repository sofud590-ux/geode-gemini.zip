#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>
#include <string>

using namespace geode::prelude;

class $modify(AIDecoEditorUI, EditorUI) {
    struct Fields {
        EventListener<web::WebTask> m_listener;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto btnSprite = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_starBtn_001.png", 1.f, CircleBaseColor::Green, CircleBaseSize::Small
        );
        auto aiBtn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(AIDecoEditorUI::onAIDecoClick)
        );
        aiBtn->setID("ai-deco-btn"_spr);

        if (auto menu = this->getChildByID("undo-menu")) {
            menu->addChild(aiBtn);
            menu->updateLayout();
        } else {
            auto newMenu = CCMenu::create();
            newMenu->addChild(aiBtn);
            newMenu->setPosition({ 55.f, 160.f });
            this->addChild(newMenu);
        }

        return true;
    }

    void onAIDecoClick(CCObject*) {
        std::string apiKey = Mod::get()->getSettingValue<std::string>("gemini-api-key");
        std::string style = Mod::get()->getSettingValue<std::string>("deco-style");

        if (apiKey.empty() || apiKey == "YOUR_API_KEY") {
            FLAlertLayer::create(
                "AI Auto Deco",
                "Chưa nhập Gemini API Key! Hãy vào cài đặt của mod để dán API Key.",
                "OK"
            )->show();
            return;
        }

        auto selected = this->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create(
                "AI Auto Deco",
                "Hãy chọn ít nhất 1 block layout trong Editor trước!",
                "OK"
            )->show();
            return;
        }

        std::string layoutData = "";
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            layoutData += "ID:" + std::to_string(obj->m_objectID) +
                          " X:" + std::to_string(static_cast<int>(obj->getPositionX())) +
                          " Y:" + std::to_string(static_cast<int>(obj->getPositionY())) + "\n";
        }

        std::string prompt =
            "You are an expert Geometry Dash 2.2 level decorator.\n"
            "Style: " + style + ".\n"
            "Layout blocks:\n" + layoutData +
            "Return ONLY a raw Geometry Dash object string separated by semicolons (;).\n"
            "Format per object: 1,<id>,2,<x>,3,<y>,24,<zLayer>,2
