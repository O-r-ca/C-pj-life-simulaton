#include "DevTools.h"

#include <GLFW/glfw3.h>

#include <cstdio>
#include <cstdlib>
#include <sstream>

DevArgs parseDevArgs(int argc, char** argv) {
    DevArgs a;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string key = argv[i], value = argv[i + 1];
        a.any = true;
        if (key == "--name") a.name = value;
        else if (key == "--seed") a.seed = static_cast<unsigned>(std::strtoul(value.c_str(), nullptr, 10));
        else if (key == "--a") a.worldA = value;
        else if (key == "--b") a.worldB = value;
        else if (key == "--screen") a.screen = value;
        else if (key == "--shot") a.shot = value;
        else if (key == "--picks") {
            std::stringstream ss(value);
            std::string tok;
            while (std::getline(ss, tok, ',')) a.picks.push_back(std::atoi(tok.c_str()));
        }
    }
    return a;
}

bool saveFramebufferBmp(const std::string& path, int width, int height) {
    std::vector<unsigned char> rgba(static_cast<size_t>(width) * height * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());

    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;

    const int rowBytes = (width * 3 + 3) & ~3;  // BMP 행은 4바이트 정렬
    unsigned char header[54] = {'B', 'M'};
    auto put32 = [&](int at, unsigned v) {
        for (int i = 0; i < 4; ++i) header[at + i] = static_cast<unsigned char>(v >> (8 * i));
    };
    put32(2, 54 + rowBytes * height);  // 파일 크기
    put32(10, 54);                     // 픽셀 시작 위치
    put32(14, 40);                     // 정보 헤더 크기
    put32(18, width);
    put32(22, height);
    header[26] = 1;   // 평면 수
    header[28] = 24;  // 픽셀당 비트
    std::fwrite(header, 1, sizeof(header), f);

    // OpenGL도 BMP도 아래 줄부터 저장한다. RGBA → BGR
    std::vector<unsigned char> row(rowBytes, 0);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const unsigned char* src = &rgba[(static_cast<size_t>(y) * width + x) * 4];
            row[x * 3 + 0] = src[2];
            row[x * 3 + 1] = src[1];
            row[x * 3 + 2] = src[0];
        }
        std::fwrite(row.data(), 1, rowBytes, f);
    }
    std::fclose(f);
    return true;
}
