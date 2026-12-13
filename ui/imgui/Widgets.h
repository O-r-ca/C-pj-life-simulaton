#pragma once
#include <imgui.h>

#include <string>

namespace ui {

void beginCard(const char* id, float width = 0, ImVec2 padding = ImVec2(18, 16));
void endCard();
void beginPanel(const char* id, ImVec2 size, ImU32 bg);
void endPanel();

void text(const std::string& s, ImFont* font, ImU32 color, bool wrap = false);
void label(const std::string& s);

void statBar(const char* name, const std::string& value, float fraction, ImU32 color);
void keyValue(const char* key, const std::string& value);
void progressBar(float fraction, float width, float height, ImU32 color);

void ageLabel(const std::string& text, bool active);
void narrative(const std::string& text, ImFont* font, ImU32 textColor, ImU32 barColor, float wrapWidth);

bool choiceButton(const char* id, int number, const std::string& text, float width);  // number 0이면 번호 없음
bool accentButton(const char* text, ImVec2 size = ImVec2(0, 0));
bool ghostButton(const char* text);
bool segmented(const char* id, const char* const* labels, int count, int* current);
float segmentedWidth(const char* const* labels, int count);

}
