#pragma once
#include <imgui.h>

#include <string>

// ImGui 위에 직접 그린 위젯들. 색과 폰트는 Theme.h를 따른다.
namespace ui {

// 카드는 내용 높이에 맞춰 늘어나고, 패널은 크기가 고정이고 스크롤된다. width 0은 가로 꽉 채움.
void beginCard(const char* id, float width = 0);
void endCard();
void beginPanel(const char* id, ImVec2 size, ImU32 bg);
void endPanel();

void text(const std::string& s, ImFont* font, ImU32 color, bool wrap = false);
void label(const std::string& s);  // 작은 회색 글씨

void statBar(const char* name, const std::string& value, float fraction, ImU32 color);
void keyValue(const char* key, const std::string& value);
void progressBar(float fraction, float width, float height, ImU32 color);

void agePill(const std::string& text, bool active);  // ──( 29세 )──
// 왼쪽에 색 막대가 붙은 단락. '\n'마다 문단을 나눠 줄 간격을 띄운다.
void narrative(const std::string& text, ImFont* font, ImU32 textColor, ImU32 barColor, float wrapWidth);

bool choiceButton(const char* id, const std::string& text, float width);
bool goldButton(const char* text, ImVec2 size = ImVec2(0, 0));
bool ghostButton(const char* text);
bool segmented(const char* id, const char* const* labels, int count, int* current);
float segmentedWidth(const char* const* labels, int count);

}  // namespace ui
