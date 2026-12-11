#pragma once
#include <string>
#include <vector>

// 개발용 명령줄: 원하는 장면까지 자동으로 진행하고 스크린샷을 남긴 뒤 끝낸다.
//   lifesim --name 테스트 --seed 2045 --a baseline --b housing_support
//           --picks 0,1,0,0 --screen compare --shot out.bmp
struct DevArgs {
    bool any = false;
    std::string name = "Test";
    unsigned seed = 2045;
    std::string worldA, worldB;  // 세계 키
    std::vector<int> picks;
    std::string screen;          // start | life | compare
    std::string shot;            // 비어 있으면 스크린샷 없음
};

DevArgs parseDevArgs(int argc, char** argv);
bool saveFramebufferBmp(const std::string& path, int width, int height);
