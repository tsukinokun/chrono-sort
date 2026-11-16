//----------------------------------------------------------------------------
//! @file   UserFiles.hpp
//! @brief  ユーザーごとのファイル（記録・設定）の置き場所
//! @detail OS のユーザー用のフォルダ（Windows は %APPDATA%、スマホはアプリ専用の場所）に置きます。
//!         以前は作業フォルダの Saves/ に置いていたので、新しい場所に無ければ一度だけ写して引き継ぎます。
//----------------------------------------------------------------------------
#pragma once
#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Core/Log.hpp>

#include <string>

namespace ChronoSort::Game {

    //! ユーザーごとのファイルのパスを返します（以前の Saves/ にだけあれば、新しい場所へ写す）。
    //! @param  [in] fileName ファイル名（例: "ChronoSort.json"）。
    //! @return ファイルのパス。
    inline Tsukino::Core::Path UserFilePath(const std::string& fileName) {
        const Tsukino::Core::Path path = Tsukino::IO::FileSystem::GetUserDataPath("Tsukino", "ChronoSort") / fileName;
        if(!Tsukino::IO::FileSystem::Exists(path)) {
            const Tsukino::Core::Path legacy = Tsukino::Core::Path("Saves") / fileName;
            if(Tsukino::IO::FileSystem::Exists(legacy)) {
                const auto data = Tsukino::IO::FileSystem::ReadBinary(legacy);
                if(Tsukino::IO::FileSystem::WriteBinary(path, data.data(), data.size())) {
                    Tsukino::Core::Log::Info("Moved " + legacy.string() + " to " + path.string());
                }
            }
        }
        return path;
    }

}    // namespace ChronoSort::Game
