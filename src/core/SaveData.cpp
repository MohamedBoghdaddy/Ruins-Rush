#include "SaveData.h"
#include <fstream>
#include <sstream>
#include <iostream>

SaveData& SaveData::Instance() {
    static SaveData instance;
    return instance;
}

void SaveData::Load() {
    std::ifstream file(SavePath());
    if (!file.is_open()) {
        std::cout << "[SaveData] No save file found, starting fresh" << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string key;
        if (!std::getline(iss, key, '=')) continue;
        std::string value;
        std::getline(iss, value);

        if (key == "totalCoins") totalCoins = std::atoi(value.c_str());
        else if (key == "highScoreDistance") highScoreDistance = std::atoi(value.c_str());
        else if (key == "highScoreCoins") highScoreCoins = std::atoi(value.c_str());
        else if (key == "unlockedSkinPurple") unlockedSkinPurple = (value == "1");
    }

    std::cout << "[SaveData] Loaded: coins=" << totalCoins
              << " bestDistance=" << highScoreDistance << std::endl;
}

void SaveData::Save() {
    std::ofstream file(SavePath());
    if (!file.is_open()) {
        std::cerr << "[SaveData] Failed to write save file" << std::endl;
        return;
    }

    file << "totalCoins=" << totalCoins << "\n";
    file << "highScoreDistance=" << highScoreDistance << "\n";
    file << "highScoreCoins=" << highScoreCoins << "\n";
    file << "unlockedSkinPurple=" << (unlockedSkinPurple ? 1 : 0) << "\n";
}

bool SaveData::ReportRun(int distance, int coinsCollected) {
    totalCoins += coinsCollected;

    bool isNewBest = distance > highScoreDistance;
    if (isNewBest) {
        highScoreDistance = distance;
        highScoreCoins = coinsCollected;
    }

    // Simple unlockable: an alternate skin tint, unlocked once enough
    // lifetime currency has been collected.
    if (!unlockedSkinPurple && totalCoins >= 200) {
        unlockedSkinPurple = true;
    }

    Save();
    return isNewBest;
}
