#include "../src/dock_sash_geometry.h"
#include <cassert>
#include <iostream>
struct Rect { long left,top,right,bottom; };
int main() {
    // Real v0.8.28 report geometry, translated by a common origin not necessary.
    const Rect center{2338,51,2766,1239};
    const Rect panes[]={{2083,68,2332,443},{2083,466,2332,841},{2083,863,2332,1239},
                        {2771,68,3070,642},{2771,665,3070,1239}};
    Rect out{}; int n=0;
    for(const auto& a:panes) for(const auto& b:panes) {
        if(!dock_sash::Horizontal(a,b,center,17,12,2,out)) continue;
        ++n;
        assert((out.top==443 && out.bottom==449) || (out.top==841 && out.bottom==846) ||
               (out.top==642 && out.bottom==648));
        assert(out.bottom<=b.top-17 && out.top==a.bottom);
    }
    assert(n==3);
    // Resized, translated and higher DPI layouts; no fixed screen coordinates.
    assert(dock_sash::Horizontal(Rect{10,30,200,300},Rect{10,323,200,700},Rect{206,13,500,700},17,12,2,out));
    assert(out.top==300 && out.bottom==306);
    assert(dock_sash::Horizontal(Rect{20,60,400,600},Rect{20,646,400,1400},Rect{412,26,1000,1400},34,24,4,out));
    assert(out.top==600 && out.bottom==612);
    assert(!dock_sash::Horizontal(panes[0],panes[3],center,17,12,2,out));
    assert(!dock_sash::Horizontal(panes[0],panes[2],center,17,12,2,out));
    assert(!dock_sash::Horizontal(panes[0],center,center,17,12,2,out));
    assert(!dock_sash::Horizontal(panes[0],Rect{2083,450,2332,841},center,17,12,2,out));
    assert(!dock_sash::Horizontal(panes[0],Rect{2083,500,2332,841},center,17,12,2,out));
    assert(!dock_sash::Horizontal(panes[0],Rect{2100,466,2332,841},center,17,12,2,out));
    std::cout << "Passed: exactly three report-derived gaps, resize/DPI examples, and six exclusions.\n";
}
