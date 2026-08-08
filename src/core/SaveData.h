#pragma once

#include <string>

// Simple key=value text file persistence for currency + best score. No
// backend/leaderboard server exists, so "leaderboard" here means a locally
// persisted best-run record.
class SaveData {
public:
    int totalCoins = 0;
    int highScoreDistance = 0;
    int highScoreCoins = 0;
    bool unlockedSkinPurple = false;

    static SaveData& Instance();

    void Load();
    void Save();

    // Returns true if this run set a new best.
    bool ReportRun(int distance, int coinsCollected);

private:
    SaveData() = default;
    std::string SavePath() const { return "savedata.txt"; }
};
