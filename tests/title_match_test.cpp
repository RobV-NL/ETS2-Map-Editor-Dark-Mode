#include "../src/title_match.h"
#include <cassert>
#include <string>
#include <iostream>
int main() {
    using namespace common;
    for(auto title : {L"Map editor", L"Map editor - /map/aus.mbd", L"*Map editor - /map/aus.mbd", L"* Map editor - /map/aus.mbd", L"*MAP EDITOR - /map/aus.mbd", L"Map editor- /map/aus.mbd"}) assert(IsEditorTitleText(title));
    for(auto title : {L"Map editorial",L"*Map editorX",L"Weather editor",L"Content browser",L"Euro Truck Simulator 2",L"",L"*"}) assert(!IsEditorTitleText(title));
    const wchar_t* items[]={L"Bezier Patch",L"Buildings",L"Bus stop",L"Camera Path",L"Camera point",L"City",L"Curve",L"Cut plane",L"Cutscene",L"Environment area",L"Far model",L"Ferry",L"Gate",L"Hookup",L"Map area",L"Map Overlay",L"Model",L"Mover",L"Prefab",L"Road",L"Sign",L"Terrain",L"Traffic area",L"Trajectory",L"Trigger",L"Visibility area"};
    unsigned n=0;
    for(auto item:items) {
        std::wstring base(item);
        assert(ClassifyFormTitle(base+L" item properties")==FormRole::Item);
        assert(ClassifyFormTitle(base+L" item properties (uid: 0x1234)")==FormRole::Item);
        assert(ClassifyFormTitle(base+L" item default properties")==FormRole::Item);
        ++n;
    }
    assert(ClassifyFormTitle(L"TRAJECTORY ITEM PROPERTIES (uid: 0x1234)")==FormRole::Item);
    assert(ClassifyFormTitle(L"New future item properties")==FormRole::Item);
    assert(ClassifyFormTitle(L"Node properties")==FormRole::Node);
    assert(ClassifyFormTitle(L"Select brush")==FormRole::Brush);
    for(auto title:{L"Weather editor",L"Find",L"Content browser",L"UI map",L"Map editor",L"Unrelated properties"}) assert(ClassifyFormTitle(title)==FormRole::None);
    std::cout << "Passed: " << n << " item types, 3 caption variants per type, modified editor captions, and exclusions.\n";
}
