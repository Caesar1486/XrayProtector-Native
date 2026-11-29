#pragma once

#include <filesystem>

#include "core/Rules.h"
#include "infra/Log.h"

namespace xray::infra {

// config.json：手写安全解析，坏字段逐条回退，不抛异常。
class ConfigFile {
public:
    ConfigFile(std::filesystem::path path, Log* log) : mPath(std::move(path)), mLog(log) {}

    [[nodiscard]] core::NormalizedConfig load();
    void                            save(core::NormalizedConfig const& config);

private:
    std::filesystem::path mPath;
    Log*                  mLog;
};

} // namespace xray::infra
