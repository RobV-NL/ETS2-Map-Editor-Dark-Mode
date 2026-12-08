#pragma once
#include <algorithm>

namespace dock_sash {
// Rect requires left/top/right/bottom signed integral members (Win32 RECT or test equivalent).
// Identify only a narrow gap above the lower pane's caption, never the caption itself.
template<class Rect>
bool Horizontal(const Rect& upper, const Rect& lower, const Rect& center,
                long caption, long limit, long tolerance, Rect& out) {
    if(caption<=0 || limit<=0 || tolerance<0 || upper.right<=upper.left ||
       lower.right<=lower.left || upper.bottom<=upper.top || lower.bottom<=lower.top) return false;
    const bool left=upper.right<=center.left && lower.right<=center.left;
    const bool right=upper.left>=center.right && lower.left>=center.right;
    if(!left && !right) return false;
    const long d1=upper.left-lower.left, d2=upper.right-lower.right;
    if(d1>tolerance || d1<-tolerance || d2>tolerance || d2<-tolerance) return false;
    if(upper.top<center.top || lower.bottom>center.bottom+1) return false;
    const long bottom=lower.top-caption;
    const long height=bottom-upper.bottom;
    if(height<=0 || height>limit) return false;
    const long l=(std::max)(upper.left,lower.left), r=(std::min)(upper.right,lower.right);
    if(r<=l) return false;
    out=Rect{l,upper.bottom,r,bottom};
    return true;
}
}
