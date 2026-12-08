#include "../src/browser_blank_geometry.h"
#include <cassert>
#include <iostream>
struct Rect { long left,top,right,bottom; };
int main() {
    Rect bands[3]{}, out{};
    // Report coordinates: 407 host and the visible asset-list wrapper.
    assert(browser_blank::Margins(Rect{2338,51,2766,1207},Rect{2342,72,2760,1202},12,bands));
    assert(bands[0].left==2338 && bands[0].right==2342 && bands[0].top==72);
    assert(bands[1].left==2760 && bands[1].right==2766);
    assert(bands[2].top==1202 && bands[2].bottom==1207);
    // List wrapper and actual list occupy the same geometry; no paint bands.
    assert(browser_blank::Margins(Rect{0,0,418,1130},Rect{0,0,418,1130},12,bands));
    for(auto b:bands) assert(b.left==b.right || b.top==b.bottom);
    // Resize/DPI scaling, reject oversized gaps or overlaps.
    assert(browser_blank::Margins(Rect{0,0,900,1200},Rect{8,42,888,1190},24,bands));
    assert(!browser_blank::Margins(Rect{0,0,900,1200},Rect{80,42,888,1190},24,bands));
    assert(!browser_blank::Margins(Rect{0,0,900,1200},Rect{-1,42,888,1190},24,bands));
    assert(!browser_blank::Margins(Rect{0,0,900,1200},Rect{8,42,888,1180},12,bands));
    assert(browser_blank::Trailing(Rect{0,0,249,376},54,out) && out.top==54 && out.bottom==376);
    assert(browser_blank::Trailing(Rect{0,0,249,376},0,out) && out.top==0);
    assert(!browser_blank::Trailing(Rect{0,0,249,376},376,out));
    assert(!browser_blank::Trailing(Rect{0,0,249,376},-1,out));
    const std::uint32_t blank[]={0xffffff,0xfafafa,0xf9fafb};
    const std::uint32_t model[]={0xffffff,0xdddddd,0xffffff};
    const std::uint32_t color[]={0xffffff,0xf4ffff};
    const std::uint32_t dark[]={0x202020};
    assert(browser_blank::FlatWhite(blank,3));
    assert(!browser_blank::FlatWhite(model,3));
    assert(!browser_blank::FlatWhite(color,2));
    assert(!browser_blank::FlatWhite(dark,1));
    assert(!browser_blank::FlatWhite(nullptr,1));
    assert(!browser_blank::FlatWhite(blank,0));
    std::cout << "Passed: report-derived 4/6/5 pixel margins, resizing and exclusions, trailing tree area and full-frame white guard.\n";
}
