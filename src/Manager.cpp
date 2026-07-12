#include "Manager.hpp"

#include <Geode/Geode.hpp>
#include <matjson.hpp>

#include <algorithm>
#include <cctype>

// The GDReplayFormat headers are vendored under src/gdr. They are header-only.
#include "gdr/gdr.hpp"

using namespace geode::prelude;

namespace {
    // Reads the first present numeric key from a JSON object, with a fallback.
    double readNum(matjson::Value const& v, std::initializer_list<char const*> keys, double def) {
        for (auto key : keys) {
            if (v.contains(key)) {
                auto num = v[key].asDouble();
                if (num.isOk()) return num.unwrap();
            }
        }
        return def;
    }

    // Reads the first present boolean key from a JSON object, with a fallback.
    bool readBool(matjson::Value const& v, std::initializer_list<char const*> keys, bool def) {
        for (auto key : keys) {
            if (v.contains(key)) {
                auto b = v[key].asBool();
                if (b.isOk()) return b.unwrap();
                auto num = v[key].asDouble();
                if (num.isOk()) return num.unwrap() != 0.0;
            }
        }
        return def;
    }
}

Manager& Manager::get() {
    static Manager instance;
    return instance;
}

void Manager::clear() {
    m_lines.clear();
    m_framerate = 240.0;
    m_macroName.clear();
    m_loaded = false;
}

bool Manager::loadFromFile(std::filesystem::path const& path) {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec)) {
        log::warn("[Rhythm Love] macro file does not exist: {}", path.string());
        return false;
    }

    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    bool ok = false;
    if (ext == ".json") {
        ok = loadJson(path);
    } else {
        // Assume binary first, then fall back to JSON just in case.
        ok = loadBinary(path);
        if (!ok) ok = loadJson(path);
    }

    if (ok) {
        std::stable_sort(m_lines.begin(), m_lines.end(),
            [](TapLine const& a, TapLine const& b) { return a.time < b.time; });
        m_macroName = path.filename().string();
        m_loaded = true;
        log::info("[Rhythm Love] loaded {} inputs from {}", m_lines.size(), m_macroName);
    } else {
        log::error("[Rhythm Love] failed to parse macro: {}", path.string());
    }
    return ok;
}

bool Manager::loadBinary(std::filesystem::path const& path) {
    auto res = gdr::Replay<>::importData(path);
    if (res.isErr()) {
        log::warn("[Rhythm Love] gdr parse error: {}", res.unwrapErr());
        return false;
    }

    auto replay = res.unwrap();
    double fps = replay.framerate > 0.0 ? replay.framerate : 240.0;
    m_framerate = fps;

    m_lines.clear();
    m_lines.reserve(replay.inputs.size());
    for (auto const& in : replay.inputs) {
        TapLine line;
        line.time = static_cast<double>(in.frame) / fps;
        line.button = in.button == 0 ? 1 : static_cast<int>(in.button);
        line.player2 = in.player2;
        line.down = in.down;
        m_lines.push_back(line);
    }
    return !m_lines.empty();
}

bool Manager::loadJson(std::filesystem::path const& path) {
    auto contentRes = utils::file::readString(path);
    if (contentRes.isErr()) {
        log::warn("[Rhythm Love] could not read file: {}", contentRes.unwrapErr());
        return false;
    }

    auto parsed = matjson::parse(contentRes.unwrap());
    if (parsed.isErr()) {
        log::warn("[Rhythm Love] invalid json macro");
        return false;
    }
    auto json = parsed.unwrap();

    double fps = readNum(json, {"framerate", "fps", "FPS", "tps"}, 240.0);
    m_framerate = fps > 0.0 ? fps : 240.0;

    // Find the array of inputs under whichever key the exporter used.
    char const* inputKeys[] = {"inputs", "macro", "actions", "clicks", "data", "presses"};
    matjson::Value const* arr = nullptr;
    for (auto key : inputKeys) {
        if (json.contains(key) && json[key].isArray()) {
            arr = &json[key];
            break;
        }
    }
    if (!arr && json.isArray()) arr = &json;
    if (!arr) return false;

    m_lines.clear();
    for (auto const& in : *arr) {
        if (!in.isObject()) continue;

        double time;
        double frame = readNum(in, {"frame", "f", "Frame"}, -1.0);
        if (frame >= 0.0) {
            time = frame / m_framerate;
        } else {
            // Some exporters store the time directly in seconds.
            double t = readNum(in, {"time", "timestamp", "x"}, -1.0);
            if (t < 0.0) continue;
            time = t;
        }

        int button = static_cast<int>(readNum(in, {"button", "btn", "b"}, 1.0));
        if (button <= 0) button = 1;

        bool player2 = readBool(in, {"player2", "2p", "p2", "player_2"}, false);
        bool down = readBool(in, {"down", "hold", "press", "pressed", "holding"}, true);

        m_lines.push_back({time, button, player2, down});
    }
    return !m_lines.empty();
}
