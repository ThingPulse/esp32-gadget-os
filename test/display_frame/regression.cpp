#include "hal/ProDisplayFrame.h"
#include <cassert>
#include <algorithm>
int main() {
  ProDisplayFrame frame;
  assert(!frame.enabled());
  uint16_t pixels[24], output[24];
  frame.begin(pixels,6,4);
  assert(std::all_of(pixels,pixels+24,[](uint16_t p){return p==0;}));
  const uint16_t first[]{1,2,3,4};
  frame.stage({1,1,2,2},first);
  const uint16_t second[]{5,6};
  frame.stage({4,2,4,3},second);
  auto a=frame.area();assert(a.x1==1&&a.y1==1&&a.x2==4&&a.y2==3);
  frame.copy(a,output);
  const uint16_t expected[]{1,2,0,0,3,4,0,5,0,0,0,6};
  assert(std::equal(output,output+12,expected));
  // Simulate in-place byte swapping in the DMA scratch buffer: shadow stays RGB565.
  std::fill(output,output+24,0xffff);
  frame.copy({1,2,4,2},output);
  assert(output[0]==3&&output[1]==4&&output[2]==0&&output[3]==5);
  frame.finish();
  const uint16_t replacement[]{9};frame.stage({2,1,2,1},replacement);
  a=frame.area();assert(a.x1==2&&a.x2==2&&a.y1==1&&a.y2==1);
  frame.copy({1,1,4,3},output);
  assert(output[0]==1&&output[1]==9&&output[7]==5&&output[11]==6);
  frame.rotate(4,6);
  frame.stage({3,5,3,5},replacement);
  frame.copy({0,5,3,5},output);
  assert(output[0]==0&&output[3]==9&&pixels[23]==9);
  frame.begin(nullptr,6,4);assert(!frame.enabled());
}
