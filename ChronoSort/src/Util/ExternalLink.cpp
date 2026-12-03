//----------------------------------------------------------------------------
//! @file   ExternalLink.cpp
//! @brief  ゲームの外の記事を開く処理の実装
//----------------------------------------------------------------------------
#include <ChronoSort/Util/ExternalLink.hpp>

#include <Tsukino/Core/Log.hpp>

#include <SDL3/SDL_misc.h>

namespace ChronoSort::Util {

    //----------------------------------------------------------------------------
    //! Wikipedia（日本語版）の記事の URL を作ります。
    //----------------------------------------------------------------------------
    std::string WikipediaUrl(const std::string& title) {
        constexpr char kHex[] = "0123456789ABCDEF";
        std::string    url    = "https://ja.wikipedia.org/wiki/";
        for(const char c : title) {
            const auto byte = static_cast<unsigned char>(c);
            if(c == ' ') {
                url += '_';
            } else if((byte >= '0' && byte <= '9') || (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') || c == '-' || c == '.' || c == '_' || c == '~') {
                url += c;
            } else {
                url += '%';
                url += kHex[byte >> 4];
                url += kHex[byte & 0x0F];
            }
        }
        return url;
    }

    //----------------------------------------------------------------------------
    //! Wikipedia の検索の URL を作ります。
    //----------------------------------------------------------------------------
    std::string WikipediaSearchUrl(const std::string& words, const std::string& language, const std::string& variant) {
        // 記事の URL の作り方（パーセント符号化）を借り、記事名の部分だけを検索語に付け替える
        const std::string article = WikipediaUrl(words);
        std::string       encoded;
        // 記事の URL では空白が下線になるので、検索語では空白（%20）に戻す（出来事名に下線は使わない）
        for(const char c : article.substr(std::string("https://ja.wikipedia.org/wiki/").size())) {
            encoded += c == '_' ? std::string("%20") : std::string(1, c);
        }
        std::string url = "https://" + language + ".wikipedia.org/w/index.php?search=" + encoded;
        if(!variant.empty()) {
            url += "&variant=" + variant;
        }
        return url;
    }

    //----------------------------------------------------------------------------
    //! URL を既定のブラウザで開きます。
    //----------------------------------------------------------------------------
    void OpenInBrowser(const std::string& url) {
        // どの OS でも、その OS の既定のブラウザで開く
        if(!SDL_OpenURL(url.c_str())) {
            Tsukino::Core::Log::Warn("Failed to open " + url + " (" + SDL_GetError() + ")");
        }
    }

}    // namespace ChronoSort::Util
