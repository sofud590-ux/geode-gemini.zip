#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class $modify(AIDecoEditorUI, EditorUI) {
    struct Fields {
        EventListener<web::WebTask> m_listener;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        // Nút bấm nhỏ gọn, dễ thao tác trên cả Android và PC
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

        // Gom thông tin tọa độ các block đã chọn
        std::string layoutData = "";
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            layoutData += fmt::format(
                "ID:{} X:{:.1f} Y:{:.1f}\n",
                obj->m_objectID, obj->getPositionX(), obj->getPositionY()
            );
        }

        std::string prompt = fmt::format(
            "You are an expert Geometry Dash 2.2 level decorator.\n"
            "Style: {}.\n"
            "Layout blocks:\n{}"
            "Return ONLY a raw Geometry Dash object string separated by semicolons (;).\n"
            "Format per object: 1,<id>,2,<x>,3,<y>,24,<zLayer>,25,<zOrder>\n"
            "Use IDs: 211 (white solid fill), 503/504/505 (glow), 1705/1706 (line details).\n"
            "No markdown, no backticks, no explanation.",
            style, layoutData
        );

        std::string url = "https://generativelanguage.googleapis.com/v1beta/models/gemini-2.5-flash:generateContent?key=" + apiKey;

        matjson::Value body = matjson::makeObject({
            {"contents", matjson::makeArray({
                matjson::makeObject({
                    {"parts", matjson::makeArray({
                        matjson::makeObject({{"text", prompt}})
                    })}
                })
            })}
        });

        auto req = web::WebRequest();
        req.bodyJSON(body);
        req.header("Content-Type", "application/json");

        Notification::create("Đang nhờ AI trang trí...", NotificationIcon::Loading)->show();

        m_fields->m_listener.bind([this](web::WebTask::Event* e) {
            if (auto res = e->getValue()) {
                if (!res->ok()) {
                    Notification::create("Lỗi gọi AI API (kiểm tra Key/Mạng)!", NotificationIcon::Error)->show();
                    return;
                }

                auto json = res->json();
                if (!json.isOk()) {
                    Notification::create("Phản hồi API không hợp lệ!", NotificationIcon::Error)->show();
                    return;
                }

                auto text = json.unwrap()["candidates"][0]["content"]["parts"][0]["text"].asString();
                if (!text.isOk()) {
                    Notification::create("Không đọc được chuỗi deco từ AI!", NotificationIcon::Error)->show();
                    return;
                }

                std::string gdString = text.unwrap();
                auto objs = m_editorLayer->createObjectsFromString(gdString, true, true);
                if (objs && objs->count() > 0) {
                    this->selectObjects(objs, true);
                    this->updateButtons();
                    Notification::create("AI Deco thành công!", NotificationIcon::Success)->show();
                } else {
                    FLAlertLayer::create("AI Deco", "AI trả về sai định dạng GD string.", "OK")->show();
                }
            }
        });

        m_fields->m_listener.setFilter(req.post(url));
    }
};
