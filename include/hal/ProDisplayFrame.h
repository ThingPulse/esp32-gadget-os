#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>

// Borrowed RGB565 shadow image. LVGL renders partial strips into this image;
// the dirty bounding rectangle is transmitted only when the refresh is complete.
class ProDisplayFrame {
public:
  struct Area { int x1, y1, x2, y2; };
  void begin(uint16_t *pixels, int width, int height) {
    pixels_ = pixels; width_ = width; height_ = height; dirty_ = false;
    if (pixels_) std::memset(pixels_, 0, size_t(width_) * height_ * 2);
  }
  // Rotation changes stride, not allocation size. Discard the old orientation.
  void rotate(int width, int height) {
    if (width*height == width_*height_) begin(pixels_,width,height);
  }
  bool enabled() const { return pixels_ != nullptr; }
  void stage(Area a, const uint16_t *source) {
    const int width = a.x2 - a.x1 + 1;
    for (int y = a.y1; y <= a.y2; ++y)
      std::memcpy(pixels_ + y * width_ + a.x1, source + (y-a.y1)*width, size_t(width)*2);
    if (!dirty_) area_ = a;
    else {
      area_.x1 = std::min(area_.x1,a.x1); area_.y1 = std::min(area_.y1,a.y1);
      area_.x2 = std::max(area_.x2,a.x2); area_.y2 = std::max(area_.y2,a.y2);
    }
    dirty_ = true;
  }
  Area area() const { return area_; }
  void copy(Area a, uint16_t *destination) const {
    const int width = a.x2-a.x1+1;
    for (int y=a.y1; y<=a.y2; ++y)
      std::memcpy(destination+(y-a.y1)*width, pixels_+y*width_+a.x1, size_t(width)*2);
  }
  void finish() { dirty_ = false; }
private:
  uint16_t *pixels_ = nullptr;
  int width_=0, height_=0;
  bool dirty_=false;
  Area area_{};
};
