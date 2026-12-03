//----------------------------------------------------------------------------
//! @file   RulesSelfTest.cpp
//! @brief  ルール判定の自己テストの実装
//----------------------------------------------------------------------------
#include <ChronoSort/Rules/RulesSelfTest.hpp>

#include <ChronoSort/Rules/CpuPlayer.hpp>
#include <ChronoSort/Rules/Deck.hpp>
#include <ChronoSort/Rules/Match.hpp>
#include <ChronoSort/Rules/RulesTuning.hpp>
#include <ChronoSort/Rules/Timeline.hpp>
#include <ChronoSort/Util/AssetPaths.hpp>
#include <ChronoSort/Util/ExternalLink.hpp>
#include <ChronoSort/Util/Localization.hpp>
#include <ChronoSort/Util/TextUtil.hpp>

#include <Tsukino/Core/Log.hpp>

#include <algorithm>
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace ChronoSort::Rules {

    namespace {

        //----------------------------------------------------------------------------
        //! 年だけを持つテスト用カードを作ります。
        //! @param  [in] id   識別子。
        //! @param  [in] year 西暦年。
        //! @return テスト用カード。
        //----------------------------------------------------------------------------
        CardData MakeCard(const char* id, int year) {
            CardData card;
            card.id   = id;
            card.year = year;
            return card;
        }

        //----------------------------------------------------------------------------
        //! 条件を確かめ、失敗したらログへ出します。
        //! @param  [in]     condition 期待どおりなら true。
        //! @param  [in]     name      テスト名。
        //! @param  [in,out] allPassed 全体の成否。失敗時に false にする。
        //----------------------------------------------------------------------------
        void Check(bool condition, const char* name, bool& allPassed) {
            if(!condition) {
                Tsukino::Core::Log::Error(std::string("[RulesSelfTest] FAILED: ") + name);
                allPassed = false;
            }
        }

        //----------------------------------------------------------------------------
        //! 年が 100 年ずつ離れたテスト用のカード一覧を作ります。
        //! @param  [in] count 枚数。
        //! @return カード一覧。
        //----------------------------------------------------------------------------
        std::vector<CardData> MakeCards(int count) {
            std::vector<CardData> cards;
            for(int i = 0; i < count; ++i) {
                cards.push_back(MakeCard("c", (i + 1) * 100));
                cards.back().id = "c" + std::to_string(i);
            }
            return cards;
        }

        //----------------------------------------------------------------------------
        //! 手番のプレイヤーの手札の先頭を、正しい（または間違った）位置に置きます。
        //! @param  [in,out] match   対局。
        //! @param  [in]     correct 正しい位置に置くなら true。
        //! @return 置いた結果。
        //----------------------------------------------------------------------------
        std::optional<PlayResult> PlayFirst(Match& match, bool correct) {
            const Player&   player = match.Players()[match.CurrentPlayerIndex()];
            const CardData& card   = player.hand.front();
            const auto      slots  = match.GetTimeline().FindCorrectSlots(card);
            size_t          slot   = slots.front();
            if(!correct) {
                // 正解以外のスロットを探す（年が全部違うので必ずある）
                for(size_t s = 0; s < match.GetTimeline().SlotCount(); ++s) {
                    if(!match.GetTimeline().IsCorrectSlot(s, card)) {
                        slot = s;
                        break;
                    }
                }
            }
            return match.Play(0, slot);
        }

        //----------------------------------------------------------------------------
        //! 対局の進行（ソロ・対戦・延長戦）を確かめます。
        //! @param  [in,out] passed 全体の成否。
        //----------------------------------------------------------------------------
        void TestMatch(bool& passed) {
            std::mt19937 rng(42);

            // ソロ
            {
                Match       solo;
                MatchConfig config;
                solo.Start(config, MakeCards(10), rng);
                Check(solo.Players().size() == 1 && solo.Players()[0].hand.size() == RulesTuning{}.soloHandSize, "solo deals hand", passed);
                Check(solo.GetTimeline().Cards().size() == 1 && solo.Lives() == RulesTuning{}.soloLives, "solo starts with one card and full lives", passed);

                const auto ok = PlayFirst(solo, true);
                Check(ok && ok->correct && ok->scoreGained > 0 && solo.Score() == ok->scoreGained, "solo correct play scores", passed);
                Check(solo.Players()[0].hand.size() == RulesTuning{}.soloHandSize, "solo refills hand after correct play", passed);

                const auto ng = PlayFirst(solo, false);
                Check(ng && !ng->correct && ng->lifeLost && solo.Lives() == RulesTuning{}.soloLives - 1, "solo wrong play loses a life", passed);
                Check(solo.Discards().size() == 1 && solo.Streak() == 0, "solo wrong play discards and resets streak", passed);
                // 出たカード：場の1枚目＋最初の手札＋2回置いた後の補充（ソロは外しても補充する）。行方は場・外れ・手札に分かれる
                Check(solo.AppearedCards().size() == 1 + static_cast<size_t>(RulesTuning{}.soloHandSize) + 2, "appeared cards count draws", passed);
                Check(solo.FateOf(ok->card) == CardFate::Placed && solo.FateOf(ng->card) == CardFate::Missed
                          && solo.FateOf(solo.Players()[0].hand.front()) == CardFate::InHand,
                      "card fate follows where the card is", passed);

                PlayFirst(solo, false);
                PlayFirst(solo, false);
                Check(solo.Outcome() == MatchOutcome::SoloFailed, "solo fails when lives run out", passed);
                Check(!solo.Play(0, 0).has_value(), "no play after match end", passed);
            }

            // ソロのクリア（全問正解）
            {
                Match       solo;
                MatchConfig config;
                solo.Start(config, MakeCards(6), rng);
                int guard = 0;
                while(solo.Outcome() == MatchOutcome::InProgress && guard++ < 20) {
                    PlayFirst(solo, true);
                }
                Check(solo.Outcome() == MatchOutcome::SoloCleared && solo.BestStreak() == 5, "solo clears when all cards placed", passed);
            }

            // 対戦：2人とも全問正解すると同じラウンドで出し切り、延長戦になる
            {
                Match       versus;
                MatchConfig config;
                config.mode = MatchMode::Versus;
                config.cpus = {CpuLevel::Normal};
                versus.Start(config, MakeCards(30), rng);
                Check(versus.Players().size() == 2 && versus.Players()[1].hand.size() == static_cast<size_t>(RulesTuning{}.InitialHandSize(2)), "versus deals by player count", passed);

                for(int turn = 0; turn < RulesTuning{}.InitialHandSize(2) * 2; ++turn) {
                    PlayFirst(versus, true);
                    versus.AdvanceTurn();
                }
                Check(versus.IsTiebreak() && versus.Outcome() == MatchOutcome::InProgress, "simultaneous finish starts tiebreak", passed);
                Check(versus.Players()[0].hand.size() == 1 && versus.Players()[1].hand.size() == 1, "tiebreak deals one card each", passed);

                // 延長戦：人間は正解、CPU は不正解 → 人間の勝ち
                PlayFirst(versus, true);
                versus.AdvanceTurn();
                const auto cpuMiss = PlayFirst(versus, false);
                Check(cpuMiss && cpuMiss->drawnCard.has_value(), "versus wrong play draws a card", passed);
                versus.AdvanceTurn();
                Check(versus.Outcome() == MatchOutcome::VersusWon && versus.Winner() == 0, "tiebreak winner decided", passed);
            }

            // 対戦：脱落者は手番が飛ばされる
            {
                Match       versus;
                MatchConfig config;
                config.mode = MatchMode::Versus;
                config.cpus = {CpuLevel::Easy, CpuLevel::Easy};
                versus.Start(config, MakeCards(40), rng);
                // 人間と CPU1 が出し切り、CPU2 は間違え続ける
                for(int turn = 0; turn < RulesTuning{}.InitialHandSize(3) * 3; ++turn) {
                    PlayFirst(versus, versus.CurrentPlayerIndex() != 2);
                    versus.AdvanceTurn();
                }
                Check(versus.IsTiebreak() && versus.Players()[2].eliminated, "non-finisher is eliminated in tiebreak", passed);
                Check(versus.CurrentPlayerIndex() == 0, "turn returns to first active player", passed);
                PlayFirst(versus, true);
                versus.AdvanceTurn();
                Check(versus.CurrentPlayerIndex() == 1, "eliminated player is skipped", passed);
            }

            // 対戦：山札が尽きて捨て札を混ぜ直しても、出たカードは同じカードを2度数えない
            {
                Match       versus;
                MatchConfig config;
                config.mode       = MatchMode::Versus;
                config.cpus       = {CpuLevel::Normal};
                const int  hand   = RulesTuning{}.InitialHandSize(2);
                const auto cards  = MakeCards(1 + hand * 2 + 1);    // 配り終えると山札は1枚
                versus.Start(config, cards, rng);
                PlayFirst(versus, false);    // 外して最後の1枚を引く
                versus.AdvanceTurn();
                PlayFirst(versus, false);    // 山札が空なので、人間が外したカードを混ぜ直して引く
                const auto& seen = versus.AppearedCards();
                bool        unique = true;
                for(size_t i = 0; i < seen.size(); ++i) {
                    for(size_t j = i + 1; j < seen.size(); ++j) {
                        unique = unique && seen[i].id != seen[j].id;
                    }
                }
                Check(seen.size() == cards.size() && unique, "reshuffled discards are not counted twice", passed);
            }
        }

        //----------------------------------------------------------------------------
        //! CPU の手の選び方を確かめます。
        //! @param  [in,out] passed 全体の成否。
        //----------------------------------------------------------------------------
        void TestCpu(bool& passed) {
            std::mt19937 rng(7);
            Timeline     timeline;
            timeline.Reset(MakeCard("a", 1000));
            timeline.TryPlace(1, MakeCard("b", 1010));

            const CardData closeCard = MakeCard("closeCard", 1005);
            const CardData farCard   = MakeCard("farCard", 1800);
            Check(CpuSuccessChance(CpuLevel::Hard, timeline, closeCard, RulesTuning{}) > CpuSuccessChance(CpuLevel::Easy, timeline, closeCard, RulesTuning{}), "hard cpu beats easy cpu", passed);
            Check(CpuSuccessChance(CpuLevel::Normal, timeline, farCard, RulesTuning{}) > CpuSuccessChance(CpuLevel::Normal, timeline, closeCard, RulesTuning{}), "farCard years are easier", passed);

            Player cpu;
            cpu.isCpu    = true;
            cpu.cpuLevel = CpuLevel::Easy;
            cpu.hand     = {closeCard, farCard};
            int correct  = 0;
            for(int i = 0; i < 200; ++i) {
                const CpuMove move = ChooseCpuMove(cpu, timeline, rng, RulesTuning{});
                Check(move.handIndex < cpu.hand.size() && move.slot < timeline.SlotCount(), "cpu move in range", passed);
                correct += timeline.IsCorrectSlot(move.slot, cpu.hand[move.handIndex]) ? 1 : 0;
            }
            // 弱い CPU でも当てずっぽうよりは当たり、全問正解はしない
            Check(correct > 60 && correct < 200, "easy cpu is fallible but not random", passed);
        }

        //----------------------------------------------------------------------------
        //! 文字列が、日本語以外の言語で使ってよい字（ASCII と Latin-1）だけでできているかを返します。
        //! フォント（Noto Sans CJK JP）にはフォールバックが無く、全角で描かれる記号（— “ ” など）は英文の中で浮くため。
        //! @param  [in] text 文字列（UTF-8）。
        //! @return 使ってよい字だけなら true。
        //----------------------------------------------------------------------------
        bool IsLatinText(const std::string& text) {
            for(size_t index = 0; index < text.size();) {
                const char32_t c = Tsukino::Core::Utf8::DecodeNext(text, index);
                if(c < 0x20 || c >= 0x100) {
                    return false;
                }
            }
            return true;
        }

        //----------------------------------------------------------------------------
        //! かな（ひらがな・カタカナ）を含むかを返します（中国語の訳に日本語が残っていないかを見る）。
        //! @param  [in] text 文字列（UTF-8）。
        //! @return かなを含めば true。
        //----------------------------------------------------------------------------
        bool HasKana(const std::string& text) {
            for(size_t index = 0; index < text.size();) {
                const char32_t c = Tsukino::Core::Utf8::DecodeNext(text, index);
                if((c >= 0x3041 && c <= 0x30FF && c != 0x30FB) || (c >= 0x31F0 && c <= 0x31FF)) {
                    return true;
                }
            }
            return false;
        }

        //----------------------------------------------------------------------------
        //! 1つの言語の文字列の表とカードの訳を確かめます。
        //! @param  [in]     allCards 全部のカード（日本語の原文）。
        //! @param  [in]     japanese 日本語の表。
        //! @param  [in]     language 確かめる言語。
        //! @param  [in]     allowed  訳の文字列に使ってよい字かを返す関数。
        //! @param  [in,out] passed   すべて通ったか。
        //----------------------------------------------------------------------------
        template <class Allowed>
        void TestLanguage(const std::vector<CardData>& allCards, const std::map<std::string, std::string>& japanese, Util::Language language, Allowed allowed,
                          bool& passed) {
            const std::string code  = Util::LanguageCode(language);
            const auto        table = Util::ReadTextTable(language);
            const auto        cards = Util::ReadCardTable(language);

            // 表のキーが揃っていること（足りないキーはログに出す）
            bool sameKeys = !japanese.empty() && japanese.size() == table.size();
            for(const auto& [key, value] : japanese) {
                if(table.find(key) == table.end()) {
                    Tsukino::Core::Log::Warn("[RulesSelfTest] " + code + ".json lacks key: " + key);
                    sameKeys = false;
                }
            }
            for(const auto& [key, value] : table) {
                if(japanese.find(key) == japanese.end()) {
                    Tsukino::Core::Log::Warn("[RulesSelfTest] ja.json lacks key: " + key);
                    sameKeys = false;
                }
            }
            Check(sameKeys, (code + ": text tables have the same keys").c_str(), passed);
            Check(std::all_of(table.begin(), table.end(), [&](const auto& entry) { return allowed(entry.second); }), (code + ": text uses the expected characters").c_str(), passed);

            // すべてのカードに題名と説明文があり、拡大した紙に収まること
            size_t missing = 0;
            size_t tooLong = 0;
            size_t badChar = 0;
            for(const CardData& card : allCards) {
                auto it = cards.find(card.id);
                if(it == cards.end() || it->second.title.empty() || it->second.caption.empty()) {
                    if(++missing <= 5) {
                        Tsukino::Core::Log::Warn("[RulesSelfTest] no " + code + " text for card: " + card.id);
                    }
                    continue;
                }
                if(Util::WrapText(std::string(it->second.caption), kCaptionCharsPerLine).size() > kCaptionMaxLines) {
                    if(++tooLong <= 5) {
                        Tsukino::Core::Log::Warn("[RulesSelfTest] " + code + " caption too long: " + card.id);
                    }
                }
                if(!allowed(it->second.title) || !allowed(it->second.caption)) {
                    if(++badChar <= 5) {
                        Tsukino::Core::Log::Warn("[RulesSelfTest] " + code + " card text has an unexpected character: " + card.id);
                    }
                }
            }
            Check(missing == 0, (code + ": every card has a title and caption").c_str(), passed);
            Check(tooLong == 0, (code + ": every caption fits the zoom sheet").c_str(), passed);
            Check(badChar == 0, (code + ": card text uses the expected characters").c_str(), passed);
        }

        //----------------------------------------------------------------------------
        //! 文字列の表とカードの訳を確かめます。
        //! @param  [in]     allCards 全部のカード（日本語の原文）。
        //! @param  [in,out] passed   すべて通ったか。
        //----------------------------------------------------------------------------
        void TestLocalization(const std::vector<CardData>& allCards, bool& passed) {
            const auto japanese = Util::ReadTextTable(Util::Language::Japanese);
            Check(std::all_of(allCards.begin(), allCards.end(), [&](const CardData& c) { return japanese.count("category." + c.category) > 0; }),
                  "every category has a name", passed);
            // 英語はフォールバックの無いラテン文字だけで、中国語は日本語のかなが残っていないこと
            TestLanguage(allCards, japanese, Util::Language::English, IsLatinText, passed);
            TestLanguage(allCards, japanese, Util::Language::ChineseSimplified, [](const std::string& text) { return !HasKana(text); }, passed);
        }

    }    // namespace

    //----------------------------------------------------------------------------
    //! ルール判定の境界ケースを実行し、結果をログへ出します。
    //----------------------------------------------------------------------------
    bool RunSelfTest() {
        bool passed = true;

        // 場：[843 ヴェルダン条約] から始める
        Timeline timeline;
        timeline.Reset(MakeCard("verdun", 843));

        // 左端・右端
        Check(timeline.IsCorrectSlot(0, MakeCard("before", 600)), "left end accepts earlier card", passed);
        Check(!timeline.IsCorrectSlot(1, MakeCard("before", 600)), "right end rejects earlier card", passed);
        Check(timeline.TryPlace(1, MakeCard("taisei", 1867)), "place later card at right end", passed);

        // 場：[843, 1867]。間の隙間
        Check(timeline.IsCorrectSlot(1, MakeCard("mid", 1600)), "middle slot accepts card in range", passed);
        Check(!timeline.IsCorrectSlot(0, MakeCard("mid", 1600)), "left end rejects card in range", passed);
        Check(!timeline.IsCorrectSlot(2, MakeCard("mid", 1600)), "right end rejects card in range", passed);

        // 同じ年は左右どちらでも正解
        Check(timeline.IsCorrectSlot(0, MakeCard("same", 843)), "same year left side", passed);
        Check(timeline.IsCorrectSlot(1, MakeCard("same", 843)), "same year right side", passed);
        Check(timeline.FindCorrectSlots(MakeCard("same", 843)).size() == 2, "same year has two correct slots", passed);

        // 紀元前（負の年）
        Check(timeline.TryPlace(0, MakeCard("qin", -221)), "BC card at left end", passed);
        Check(!timeline.IsCorrectSlot(1, MakeCard("rome", -753)), "older BC card rejected after newer BC card", passed);
        Check(timeline.IsCorrectSlot(0, MakeCard("rome", -753)), "older BC card accepted before newer BC card", passed);

        // 間違いでは列が変わらないこと
        const size_t countBefore = timeline.Cards().size();
        Check(!timeline.TryPlace(3, MakeCard("wrong", 1000)), "wrong placement is rejected", passed);
        Check(timeline.Cards().size() == countBefore, "wrong placement keeps timeline unchanged", passed);

        // 範囲外のスロット
        Check(!timeline.IsCorrectSlot(timeline.SlotCount(), MakeCard("any", 2000)), "out of range slot is rejected", passed);

        // 人数ごとの手札枚数
        Check(RulesTuning{}.InitialHandSize(2) == 6 && RulesTuning{}.InitialHandSize(3) == 6, "hand size for 2-3 players", passed);
        Check(RulesTuning{}.InitialHandSize(4) == 5 && RulesTuning{}.InitialHandSize(5) == 5, "hand size for 4-5 players", passed);
        Check(RulesTuning{}.InitialHandSize(6) == 4 && RulesTuning{}.InitialHandSize(8) == 4, "hand size for 6-8 players", passed);

        // 山札
        Deck deck;
        deck.Add(MakeCard("a", 1));
        deck.Add(MakeCard("b", 2));
        Check(deck.Draw().has_value() && deck.Remaining() == 1, "deck draw reduces count", passed);
        deck.Draw();
        Check(!deck.Draw().has_value(), "empty deck returns nullopt", passed);

        // 同梱デッキが読めること
        Deck japan;
        Deck world;
        Check(japan.LoadFromFile(Util::AssetPaths::Deck("japan")) && japan.Remaining() > 0, "load japan deck", passed);
        Check(world.LoadFromFile(Util::AssetPaths::Deck("world")) && world.Remaining() > 0, "load world deck", passed);

        // 出題の範囲で絞る
        const auto japanCards = LoadCards(CardRange::Japan);
        const auto worldCards = LoadCards(CardRange::World);
        Check(!japanCards.empty() && std::all_of(japanCards.begin(), japanCards.end(), [](const CardData& c) { return c.region == "JP"; }),
              "japan range has only JP cards", passed);
        Check(!worldCards.empty() && std::all_of(worldCards.begin(), worldCards.end(), [](const CardData& c) { return c.region == "WORLD"; }),
              "world range has only WORLD cards", passed);
        Check(japanCards.size() + worldCards.size() == LoadCards(CardRange::All).size(), "ranges split all cards", passed);
        Check(RangeFromKey(RangeKey(CardRange::World)) == CardRange::World && RangeFromKey("unknown") == CardRange::All, "range key round trip", passed);

        // 出題の難易度で絞る（やさしい ⊂ ふつう ⊂ むずかしい。やさしいでも対局が回る枚数がある）
        const auto allCards = LoadCards(CardRange::All);
        Check(std::all_of(allCards.begin(), allCards.end(), [](const CardData& c) { return c.difficulty >= 1 && c.difficulty <= 3; }), "every card has a difficulty", passed);
        for(CardRange range : {CardRange::Japan, CardRange::World, CardRange::All}) {
            const size_t easy   = LoadCards(range, CardDifficulty::Easy).size();
            const size_t normal = LoadCards(range, CardDifficulty::Normal).size();
            const size_t hard   = LoadCards(range, CardDifficulty::Hard).size();
            Tsukino::Core::Log::Info(std::string("[RulesSelfTest] ") + RangeKey(range) + " cards: easy " + std::to_string(easy) + ", normal " + std::to_string(normal) +
                                     ", hard " + std::to_string(hard));
            Check(100 <= easy && easy < normal && normal < hard, "difficulty widens the deck", passed);
        }
        Check(std::all_of(allCards.begin(), allCards.end(), [](const CardData& c) { return !c.caption.empty() && !c.wiki.empty(); }), "every card has a caption and an article", passed);
        Check(std::all_of(allCards.begin(), allCards.end(), [](const CardData& c) { return Util::WrapText(std::string(c.caption), kCaptionCharsPerLine).size() <= kCaptionMaxLines; }),
              "every caption fits the zoom sheet", passed);
        Check(Util::WrapText("あいう。えお", 3) == std::vector<std::string>{"あいう。", "えお"}, "wrap hangs punctuation", passed);
        Check(Util::WrapText("あい「うえ", 3) == std::vector<std::string>{"あい", "「うえ"}, "wrap keeps an opening bracket with its text", passed);
        Check(Util::WrapText("あい1234", 3) == std::vector<std::string>{"あい", "1234"}, "wrap keeps a number whole", passed);
        Check(Util::WikipediaUrl("大和 (戦艦)") == "https://ja.wikipedia.org/wiki/%E5%A4%A7%E5%92%8C_%28%E6%88%A6%E8%89%A6%29", "article url is percent encoded", passed);
        Check(DifficultyFromKey(DifficultyKey(CardDifficulty::Easy)) == CardDifficulty::Easy && DifficultyFromKey("unknown") == CardDifficulty::Hard,
              "difficulty key round trip", passed);
        Check(Util::WrapText("the quick brown fox", 5) == std::vector<std::string>{"the quick", "brown fox"}, "wrap breaks english at spaces", passed);
        Check(Util::WrapText("abcdefghijkl", 3) == std::vector<std::string>{"abcdef", "ghijkl"}, "wrap cuts a word longer than a line", passed);

        TestLocalization(allCards, passed);

        TestMatch(passed);
        TestCpu(passed);

        Tsukino::Core::Log::Info(passed ? "[RulesSelfTest] All tests passed." : "[RulesSelfTest] Some tests FAILED.");
        return passed;
    }

}    // namespace ChronoSort::Rules
