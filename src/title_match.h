#pragma once
#include <string_view>

namespace common {
constexpr wchar_t LowerAscii(wchar_t c) noexcept {
    return c>=L'A' && c<=L'Z' ? static_cast<wchar_t>(c-L'A'+L'a') : c;
}
constexpr bool StartsTitle(std::wstring_view s, std::wstring_view prefix) noexcept {
    if(s.size()<prefix.size()) return false;
    for(std::size_t i=0;i<prefix.size();++i) if(LowerAscii(s[i])!=LowerAscii(prefix[i])) return false;
    return true;
}
constexpr bool EndsTitle(std::wstring_view s, std::wstring_view suffix) noexcept {
    return s.size()>=suffix.size() && StartsTitle(s.substr(s.size()-suffix.size()),suffix);
}
constexpr bool EqualTitle(std::wstring_view s, std::wstring_view expected) noexcept {
    return s.size()==expected.size() && StartsTitle(s,expected);
}
constexpr std::wstring_view TrimTitle(std::wstring_view s) noexcept {
    while(!s.empty() && (s.front()==L' ' || s.front()==L'\t')) s.remove_prefix(1);
    while(!s.empty() && (s.back()==L' ' || s.back()==L'\t')) s.remove_suffix(1);
    return s;
}
// SCS prefixes the editor caption with an asterisk when the map is modified.
// Keep the original title boundary check: this is not a general substring match.
constexpr bool IsEditorTitleText(std::wstring_view title) noexcept {
    title=TrimTitle(title);
    if(!title.empty() && title.front()==L'*') { title.remove_prefix(1); title=TrimTitle(title); }
    constexpr std::wstring_view prefix=L"Map editor";
    return StartsTitle(title,prefix) && (title.size()==prefix.size() ||
        title[prefix.size()]==L' ' || title[prefix.size()]==L'-');
}

enum class FormRole { None, Item, Node, Brush };
// Match the existing shared form title family, not a list of individual item types.
// The HWND/process/thread/class checks remain in theme.cpp.
constexpr FormRole ClassifyFormTitle(std::wstring_view title) noexcept {
    title=TrimTitle(title);
    if(EqualTitle(title,L"select brush")) return FormRole::Brush;
    if(EqualTitle(title,L"node properties") || StartsTitle(title,L"node properties (")) return FormRole::Node;
    const auto suffix=title.find(L" (");
    if(suffix!=std::wstring_view::npos) title=TrimTitle(title.substr(0,suffix));
    if(EqualTitle(title,L"item properties") || EqualTitle(title,L"item default properties") ||
        EndsTitle(title,L" item properties") || EndsTitle(title,L" item default properties")) return FormRole::Item;
    return FormRole::None;
}
}
