//----------------------------------------------------------------------------
//! @file   LanguageFont.hpp
//! @brief  表示言語に合わせた画面のフォント
//! @detail 画面の文字は、フォントを指定しなければエンジンの既定のフォント（Noto Sans CJK JP）で描かれます。
//!         中国語（簡体字）のときだけ、既定のフォントを Noto Sans CJK SC に差し替えます
//!         （日中で共通する字を、中国の字形で描くため）。ほかの言語ではエンジンのフォントに戻します。
//----------------------------------------------------------------------------
#pragma once

namespace Tsukino::EngineIntegration {
    struct EngineContext;
}    // namespace Tsukino::EngineIntegration

namespace ChronoSort::Game {

    //! 今の表示言語に合わせて、画面の既定のフォントを差し替えます。
    //! 読込画面が始まるたびに呼びます（起動時と、タイトルで言語を選び直したとき）。
    //! @param  [in,out] context エンジンの文脈。
    void ApplyLanguageFont(Tsukino::EngineIntegration::EngineContext& context);

}    // namespace ChronoSort::Game
