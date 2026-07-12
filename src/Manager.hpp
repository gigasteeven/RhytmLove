#pragma once

#include <filesystem>
#include <string>
#include <vector>

// A single tap-line derived from a macro input.
struct TapLine {
    double time;   // physics time in seconds
    int button;    // 1 = jump, 2 = left, 3 = right
    bool player2;  // whether it belongs to player 2
    bool down;     // true = press, false = release
};

// Holds the currently loaded macro and exposes it to the overlay.
class Manager {
public:
    static Manager& get();

    // Loads a macro from a .gdr (binary) or .json / .gdr.json file.
    bool loadFromFile(std::filesystem::path const& path);
    void clear();

    bool isLoaded() const { return m_loaded; }
    std::string const& macroName() const { return m_macroName; }
    std::vector<TapLine> const& lines() const { return m_lines; }
    double framerate() const { return m_framerate; }

private:
    bool loadBinary(std::filesystem::path const& path);
    bool loadJson(std::filesystem::path const& path);

    std::vector<TapLine> m_lines;
    double m_framerate = 240.0;
    std::string m_macroName;
    bool m_loaded = false;
};
