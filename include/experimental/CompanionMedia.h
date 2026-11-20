#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace native_app::companion {
// RAM-only, one artwork and one expiring command. No network URLs or credentials.
class MediaState {
    std::vector<uint8_t> pixels_;
    std::string transfer_, ready_, command_;
    uint64_t command_time_=0;
    uint32_t sequence_=0;
public:
    static constexpr size_t image_bytes=160*160*2;
    int artwork(const char *json,size_t size);
    const std::vector<uint8_t>* image(const char *id)const;
    int enqueue(const char *target,const char *action,uint64_t now);
    std::string take(uint64_t now);
    void clear();
};
}
