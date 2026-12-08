#pragma once
#include <cstddef>
#include <cstdint>
#include <algorithm>
namespace browser_blank {
template<class Rect> bool Trailing(const Rect& client,long bottom,Rect& out) {
    if(client.right<=client.left || client.bottom<=client.top || bottom<client.top || bottom>=client.bottom) return false;
    out=Rect{client.left,bottom,client.right,client.bottom}; return true;
}
// The top margin contains the asset breadcrumb and is deliberately untouched.
template<class Rect> bool Margins(const Rect& c,const Rect& i,long limit,Rect (&out)[3]) {
    if(limit<=0 || c.right<=c.left || c.bottom<=c.top || i.right<=i.left || i.bottom<=i.top ||
       i.left<c.left || i.right>c.right || i.top<c.top || i.bottom>c.bottom ||
       i.left-c.left>limit || c.right-i.right>limit || c.bottom-i.bottom>limit) return false;
    out[0]=Rect{c.left,i.top,i.left,i.bottom};
    out[1]=Rect{i.right,i.top,c.right,i.bottom};
    out[2]=Rect{c.left,i.bottom,c.right,c.bottom};
    return true;
}
inline bool FlatWhite(const std::uint32_t* p,std::size_t n) {
    if(!p || !n) return false;
    for(std::size_t i=0;i<n;++i) {
        int r=(p[i]>>16)&255,g=(p[i]>>8)&255,b=p[i]&255;
        if((std::min)({r,g,b})<244 || (std::max)({r,g,b})-(std::min)({r,g,b})>5) return false;
    }
    return true;
}
}
