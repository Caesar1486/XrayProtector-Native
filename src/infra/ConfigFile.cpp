#include "infra/ConfigFile.h"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace xray::infra {

namespace {
using nlohmann::json;

constexpr std::size_t kMaxFileBytes = 1U * 1024U * 1024U;

bool readBool(json const& node, char const* key, bool fallback) {
    auto it = node.find(key);
    return it != node.end() && it->is_boolean() ? it->get<bool>() : fallback;
}

int readInt(json const& node, char const* key, int fallback) {
    auto it = node.find(key);
    return it != node.end() && it->is_number_integer() ? it->get<int>() : fallback;
}

void readList(json const& node, char const* key, std::vector<std::string>& out) {
    auto it = node.find(key);
    if (it == node.end() || !it->is_array()) return;
    out.clear();
    for (auto const& entry : *it) {
        if (entry.is_string()) out.push_back(entry.get<std::string>());
    }
}

} // namespace

core::NormalizedConfig ConfigFile::load() {
    core::RelocateConfig raw;
    raw.watched = {};
    raw.fillers = {};

    std::ifstream file(mPath, std::ios::binary);
    if (!file) {
        auto fresh = core::normalize(raw);
        save(fresh);
        if (mLog) mLog->info("未找到 " + mPath.string() + "，已写出默认配置");
        return fresh;
    }

    std::error_code ec;
    auto const      size = std::filesystem::file_size(mPath, ec);
    if (!ec && size > kMaxFileBytes) {
        if (mLog) mLog->error("配置文件过大，回退默认：" + mPath.string());
        return core::normalize(raw);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    json doc = json::parse(buffer.str(), nullptr, false);
    if (doc.is_discarded() || !doc.is_object()) {
        if (mLog) mLog->error("配置文件不是合法 JSON，回退默认：" + mPath.string());
        return core::normalize(raw);
    }

    raw.enabled  = readBool(doc, "enabled", raw.enabled);
    raw.fakeFill = readBool(doc, "fakeFill", raw.fakeFill);
    raw.radius   = readInt(doc, "radius", raw.radius);
    raw.maxShift = readInt(doc, "maxShift", raw.maxShift);
    readList(doc, "watched", raw.watched);
    readList(doc, "fillers", raw.fillers);

    auto normalized = core::normalize(raw);
    if (mLog) {
        for (auto const& warning : normalized.warnings) mLog->warn(warning);
    }
    return normalized;
}

void ConfigFile::save(core::NormalizedConfig const& config) {
    json doc;
    auto const& c   = config.config;
    doc["enabled"]  = c.enabled;
    doc["radius"]   = c.radius;
    doc["maxShift"] = c.maxShift;
    doc["fakeFill"] = c.fakeFill;
    doc["watched"]  = c.watched;
    doc["fillers"]  = c.fillers;

    std::ofstream out(mPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        if (mLog) mLog->error("写配置失败：" + mPath.string());
        return;
    }
    out << doc.dump(4) << '\n';
}

} // namespace xray::infra
