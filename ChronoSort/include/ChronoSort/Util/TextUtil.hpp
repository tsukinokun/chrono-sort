//----------------------------------------------------------------------------
//! @file   TextUtil.hpp
//! @brief  文字列の小道具
//! @detail 文字列はすべて UTF-8 です（デッキ JSON・言語の表・FontComponent）。
//!         FontComponent は1行しか描かないので、長い文の行分けをここで行います。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/Utf8.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace ChronoSort::Util {

    //! 文を行に分けます。ラテン文字（アクセント付きを含む）などの半角の文字は全角の半分に数えます。
    //! 句読点や閉じ括弧は行頭に置かず（前の行にぶら下げる）、開き括弧は行末に置きません。
    //! 英単語や数字の並びは途中で切らず、空白の所で折り返します（行の頭と終わりの空白は捨てる）。
    //! 1行に入らないほど長い語だけは、語の途中で切ります。
    //! @param  [in] text         文（UTF-8）。
    //! @param  [in] charsPerLine 1行の字数（全角）。
    //! @return 行の一覧（UTF-8）。
    inline std::vector<std::string> WrapText(std::string_view text, size_t charsPerLine) {
        constexpr std::u32string_view kNoLineStart = U"、。，．）」』】〉》・ー？！；：”’";
        constexpr std::u32string_view kNoLineEnd   = U"（「『【〈《“‘";
        const auto isHalfWidth = [](char32_t c) { return c < 0x0250; };    // ASCII・Latin-1・ラテン文字拡張
        const auto isWordChar  = [&](char32_t c) { return isHalfWidth(c) && c != U' '; };

        // 1文字ずつ数えるため、コードポイントの並びにしてから分ける
        std::u32string chars;
        for(size_t index = 0; index < text.size();) {
            chars.push_back(Tsukino::Core::Utf8::DecodeNext(text, index));
        }

        std::vector<std::string> lines;
        size_t                   start = 0;
        while(start < chars.size()) {
            // 折り返した後の行は空白から始めない
            while(start < chars.size() && chars[start] == U' ') {
                ++start;
            }
            if(start >= chars.size()) {
                break;
            }

            // 1行に入るところまで進める
            size_t end   = start;
            size_t width = 0;    // 半角で数えた幅
            while(end < chars.size() && width + (isHalfWidth(chars[end]) ? 1 : 2) <= charsPerLine * 2) {
                width += isHalfWidth(chars[end]) ? 1 : 2;
                ++end;
            }
            if(end == start) {
                ++end;
            }
            if(end < chars.size()) {
                while(end < chars.size() && kNoLineStart.find(chars[end]) != std::u32string_view::npos) {
                    ++end;
                }
                const size_t fitted = end;
                while(end > start + 1 && end < chars.size() &&
                      (kNoLineEnd.find(chars[end - 1]) != std::u32string_view::npos || (isWordChar(chars[end - 1]) && isWordChar(chars[end])))) {
                    --end;
                }
                // 行の頭から1語だけで入りきらないなら、語の途中で切るしかない
                if(end == start + 1 && isWordChar(chars[start]) && isWordChar(chars[end])) {
                    end = fitted;
                }
            }

            size_t last = end;
            while(last > start && chars[last - 1] == U' ') {
                --last;
            }
            std::string line;
            for(size_t i = start; i < last; ++i) {
                Tsukino::Core::Utf8::Append(line, chars[i]);
            }
            lines.push_back(std::move(line));
            start = end;
        }
        return lines;
    }

}    // namespace ChronoSort::Util
