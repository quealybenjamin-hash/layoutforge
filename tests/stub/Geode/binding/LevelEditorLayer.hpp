#pragma once
#include <Geode/binding/GameObject.hpp>
class LevelEditorLayer {
public:
    int created = 0;
    int lastID = 0;
    GameObject* createObject(int objectID, cocos2d::CCPoint position, bool noUndo);
};
