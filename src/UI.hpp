#pragma once
#include "Timing.hpp"
namespace cocos2d { class CCNode; }
cocos2d::CCNode* makeOverlay();
void refreshOverlay(cocos2d::CCNode* node);
void showInformation(cocos2d::CCNode* node, timing::Window w);
void openSettings();
void refreshActiveOverlay();
