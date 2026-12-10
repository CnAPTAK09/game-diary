#pragma once
// Зберігання щоденника у JSON-файлі. Формат спільний з C#-версією:
// { "version": 1, "games": [ { "type": "story", ... }, ... ] }
#include <string>

#include "services/IStorage.h"

class JsonStorage final : public IStorage {
public:
    explicit JsonStorage(std::string path);

    LoadResult load() override;
    void save(const std::vector<GamePtr>& games) override;
    std::string location() const override { return path_; }

private:
    std::string path_;
};
