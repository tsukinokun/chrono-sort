//----------------------------------------------------------------------------
//! @file   LanguageFont.cpp
//! @brief  表示言語に合わせた画面のフォントの実装
//----------------------------------------------------------------------------
#include <ChronoSort/Game/LanguageFont.hpp>

#include <ChronoSort/Util/AssetPaths.hpp>
#include <ChronoSort/Util/Localization.hpp>

#include <Tsukino/BuiltIn/BuiltInAssets.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <optional>

namespace ChronoSort::Game {

    //----------------------------------------------------------------------------
    //! 今の表示言語に合わせて、画面の既定のフォントを差し替えます。
    //----------------------------------------------------------------------------
    void ApplyLanguageFont(Tsukino::EngineIntegration::EngineContext& context) {
        auto& fonts = context.builtinAssets->fonts;
        // エンジンの既定のフォントは、初めて差し替える前に覚えておき、日本語・英語に戻すときに使う
        static std::optional<Tsukino::Asset::AssetHandle> engineFont;
        if(!engineFont) {
            engineFont = fonts.defaultFont;
        }
        if(Util::CurrentLanguage() == Util::Language::ChineseSimplified) {
            fonts.defaultFont = context.assetManager->Load(Tsukino::Core::Path(Util::AssetPaths::kChineseFont));
        } else {
            fonts.defaultFont = *engineFont;
        }
    }

}    // namespace ChronoSort::Game
