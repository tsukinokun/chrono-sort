//----------------------------------------------------------------------------
//! @file   TitleScene.hpp
//! @brief  タイトル画面
//! @detail カードが散らばった机を背景に、ピンやテープで留めたメモ紙をメニューとして並べます。
//!         題字の下のしおり3枚で出題の範囲（日本史・世界史・通史）を選び、選んだ範囲は記録に残して次回も使います。
//!         CPU 対戦を選ぶと、人数と強さを選ぶ紙が机の上に置かれます。
//----------------------------------------------------------------------------
#pragma once
#include <ChronoSort/Game/SaveData.hpp>
#include <ChronoSort/Rules/Match.hpp>
#include <ChronoSort/Scene/DeskStage.hpp>
#include <ChronoSort/UI/OptionsSheet.hpp>
#include <ChronoSort/UI/PaperLayout.hpp>
#include <ChronoSort/UI/PaperUI.hpp>

#include <Tsukino/Core/ECS/Entity/Entity.hpp>
#include <Tsukino/EngineIntegration/Scene/GameSceneBase.hpp>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ChronoSort::Scene {

    //! タイトル画面です。
    class TitleScene : public Tsukino::EngineIntegration::GameSceneBase {
    public:
        TitleScene()           = default;
        ~TitleScene() override = default;

        //! シーンを更新します。
        //! @param  [in] api       エンジン API。
        //! @param  [in] deltaTime 経過時間（秒）。
        void OnUpdate(Tsukino::EngineIntegration::EngineAPI& api, float deltaTime) override;

        //! シーンの終了処理を行います。
        void OnExit() override;

    private:

        //! シーンを初期化します。
        //! @param  [in] api エンジン API。
        void OnInitialize(Tsukino::EngineIntegration::EngineAPI& api) override;

        //! メニューのメモ紙を1枚作ります。
        //! @param  [in] label    見出し。
        //! @param  [in] note     補足（空なら出さない）。
        //! @param  [in] layout   置き方の名前（Data/UI/Title.json）。
        //! @param  [in] delay    滑り込む遅れ（秒）。
        //! @param  [in] fastener 留め具（"pin.png" か "tape.png"）。
        //! @param  [in] icon     見出しの左に添える印の置き方（Title.json の名前。nullptr なら添えない）。
        //! @return 作成した紙片。
        Tsukino::ECS::Entity CreateMenuNote(const std::string& label, const std::string& note, const std::string& layout, float delay, const char* fastener,
                                            const char* icon = nullptr);

        //! CPU 対戦の設定の紙を開きます。
        void OpenVersusSheet();

        //! CPU 対戦の設定の紙を閉じます。
        void CloseVersusSheet();

        //! しおりの段（出題の範囲・難易度）です。
        struct TabRow {
            Tsukino::ECS::Entity                              group  = entt::null;    // しおりの組（選択肢）
            Tsukino::ECS::Entity                              ribbon = entt::null;    // 選んでいるしおりに垂らす紐
            std::string                                       ribbonLayout;           // 紐の置き方（Title.json の名前）
            std::vector<std::pair<int, Tsukino::ECS::Entity>> holders;                // しおりの値と、持ち上げる入れ物
        };

        //! しおり1枚の作り方です。
        struct TabSpec {
            int          value = 0;    // 選んだときの値
            const char*  layout;       // 置き方（Title.json の名前）
            std::string label;        // 表の文字
            std::string note;         // 下に添える小さな文字（無ければ空）
        };

        //! しおりの段を作ります。
        //! @param  [out] row          作った段。
        //! @param  [in]  tabs         しおり（左から）。
        //! @param  [in]  selected     選んでいる値。
        //! @param  [in]  labelScale   表の文字の大きさ。
        //! @param  [in]  ribbonLayout 紐の置き方（Title.json の名前）。
        //! @param  [in]  delay        最初のしおりが滑り込み始めるまでの待ち（秒）。
        void CreateTabRow(TabRow& row, const std::vector<TabSpec>& tabs, int selected, float labelScale, const char* ribbonLayout, float delay);

        //! 段の紐を、選んでいるしおりへ付け替えます。
        //! @param  [in,out] row     段。
        //! @param  [in]     value   選んでいる値。
        //! @param  [in]     changed 選び直したなら true（上から垂らし直す）。
        void HangRibbon(TabRow& row, int value, bool changed);

        //! 出題の範囲と難易度のしおりを作ります。
        //! @param  [in] title 題字の紙片（「出題」「難易度」の見出しを貼る）。
        void CreateProblemTabs(Tsukino::ECS::Entity title);

        //! 出題の範囲か難易度を選び直したときに、記録のメモと保存を更新します。
        void OnProblemSetChanged();

        //! 記録のメモを、選んでいる範囲の記録に合わせます（記録が無ければ引っ込める）。
        //! @param  [in] slideDelay 出すときに滑り込み始めるまでの待ち（秒）。
        void RefreshRecordMemo(float slideDelay = 0.0f);

        std::unique_ptr<UI::PaperUI> m_ui;       // 紙片の部品
        UI::PaperLayout              m_layout;   // 紙片の置き方（Data/UI/Title.json）
        DeskStage                    m_stage;    // 背景の机

        // 出題の範囲と難易度
        Rules::CardRange      m_range      = Rules::CardRange::All;         // 選んでいる範囲
        Rules::CardDifficulty m_difficulty = Rules::CardDifficulty::Hard;   // 選んでいる難易度
        TabRow                m_rangeRow;                                   // 範囲のしおり
        TabRow                m_difficultyRow;                              // 難易度のしおり

        // 記録のメモ
        Tsukino::ECS::Entity              m_record      = entt::null;    // メモの紙片
        Tsukino::ECS::Entity              m_recordTitle = entt::null;    // 見出し
        std::vector<Tsukino::ECS::Entity> m_recordLines;           // 記録の行
        bool                              m_recordShown = false;   // 出しているか

        Tsukino::ECS::Entity m_solo    = entt::null;
        Tsukino::ECS::Entity m_versus  = entt::null;
        Tsukino::ECS::Entity m_credits = entt::null;
        Tsukino::ECS::Entity m_quit    = entt::null;
        Tsukino::ECS::Entity m_settings = entt::null;

        std::unique_ptr<UI::OptionsSheet> m_options;    // 設定の紙

        // CPU 対戦の設定
        Tsukino::ECS::Entity m_sheet      = entt::null;    // 設定の紙
        Tsukino::ECS::Entity m_countGroup = entt::null;    // 人数の札の組
        Tsukino::ECS::Entity m_levelGroup = entt::null;    // 強さの札の組
        Tsukino::ECS::Entity m_start      = entt::null;    // 始める
        Tsukino::ECS::Entity m_cancel     = entt::null;    // やめる
        int                  m_cpuCount   = 2;             // 選んだ CPU の人数
        Rules::CpuLevel      m_cpuLevel   = Rules::CpuLevel::Normal;    // 選んだ強さ
    };

}    // namespace ChronoSort::Scene
