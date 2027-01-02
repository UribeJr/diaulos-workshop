#include "backup.h"
#include "../launcher_files.h"
#include "../launcher_text.h"
#include "../save_file.h"

#include <array>
#include <ctime>
#include <fstream>
#include <nlohmann/json.hpp>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using nlohmann::json;
using Port::Tr;
using Port::TrF;

namespace DsBackup {
namespace {
constexpr const char* kFormat = "diaulos-ds-backup";
constexpr int kVersion = 1;
const char* Damaged() { return Tr("This is not a Diaulos DS backup, or the file is damaged."); }
const char* Unreadable() { return Tr("The settings could not be read, so no backup was made."); }
constexpr const char* kPads = "gamecontrollerdb.txt";
constexpr size_t kSaveLimit = 1u << 20;
constexpr const char* kStadium = "stadium"; // the one save of Stadium 2 itself
constexpr const char* kSaveKey = "gLauncher.Save";
// What the port and the Prime Cup keep beside it
constexpr const char* kSides[] = { ".hue", ".shiny", ".memory", ".glccup", ".jpdecor", ".primecup", ".tower-25", ".tower-50", ".tower-75", ".tower-100", ".orange" };

bool ReadFile(const fs::path& path, std::vector<uint8_t>& data, size_t limit) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) return false;
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in || in.tellg() < 0 || in.tellg() > static_cast<std::streamoff>(limit)) return false;
    data.resize(static_cast<size_t>(in.tellg()));
    in.seekg(0);
    return data.empty() || bool(in.read(reinterpret_cast<char*>(data.data()), data.size()));
}

constexpr char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string Encode(const std::vector<uint8_t>& data) {
    std::string text;
    text.reserve((data.size() + 2) / 3 * 4);
    for (size_t i = 0; i < data.size(); i += 3) {
        const size_t left = data.size() - i;
        const uint32_t v = data[i] << 16 | (left > 1 ? data[i + 1] << 8 : 0) | (left > 2 ? data[i + 2] : 0);
        text += kDigits[v >> 18];
        text += kDigits[v >> 12 & 63];
        text += left > 1 ? kDigits[v >> 6 & 63] : '=';
        text += left > 2 ? kDigits[v & 63] : '=';
    }
    return text;
}

std::vector<uint8_t> Decode(const std::string& text) { // throws on anything Encode does not write
    static const auto values = [] {
        std::array<int, 256> table;
        table.fill(-1);
        for (int i = 0; i < 64; i++) table[static_cast<uint8_t>(kDigits[i])] = i;
        return table;
    }();
    if (text.size() % 4 != 0) throw std::runtime_error("base64");
    size_t pad = 0;
    while (pad < 2 && pad < text.size() && text[text.size() - 1 - pad] == '=') pad++;
    std::vector<uint8_t> data;
    data.reserve(text.size() / 4 * 3);
    for (size_t i = 0; i < text.size(); i += 4) {
        uint32_t v = 0;
        for (size_t j = i; j < i + 4; j++) {
            const int digit = j >= text.size() - pad ? 0 : values[static_cast<uint8_t>(text[j])];
            if (digit < 0) throw std::runtime_error("base64");
            v = v << 6 | digit;
        }
        for (int shift = 16; shift >= 0; shift -= 8) data.push_back(static_cast<uint8_t>(v >> shift));
    }
    data.resize(data.size() - pad);
    return data;
}

// The settings are nested by the dots in their names: "gLauncher.Gb1.Rom" is CVars/gLauncher/Gb1/Rom.
json::json_pointer Pointer(const std::string& key) {
    std::string path = "/CVars/" + key;
    for (char& c : path)
        if (c == '.') c = '/';
    return json::json_pointer(path);
}
std::string Text(const json& config, const std::string& key) {
    const auto at = Pointer(key);
    return config.contains(at) && config.at(at).is_string() ? config.at(at).get<std::string>() : "";
}
fs::path Resolved(const std::string& path, const fs::path& directory) {
    return fs::u8path(Port::ResolveLauncherPath(path, directory));
}
bool Exists(const std::string& path, const fs::path& directory) {
    std::error_code ec;
    return !path.empty() && fs::is_regular_file(Resolved(path, directory), ec);
}

std::string GbKey(int slot, const char* name) { return "gLauncher.Gb" + std::to_string(slot) + "." + name; }

// title, type and checksum of a Game Boy ROM's header; "" if it cannot be read
std::string CartHeader(const fs::path& rom) {
    std::ifstream in(rom, std::ios::binary);
    std::vector<uint8_t> header(0x1C);
    in.seekg(0x134);
    return in.read(reinterpret_cast<char*>(header.data()), header.size()) ? Encode(header) : "";
}

void ReadSide(const fs::path& save, std::map<std::string, std::vector<uint8_t>>& side) {
    for (const char* suffix : kSides) {
        std::vector<uint8_t> data;
        if (ReadFile(fs::u8path(Port::PathUtf8(save) + suffix), data, kSaveLimit)) side[suffix] = std::move(data);
    }
}

// a plain file name, whatever the backup says
std::string PlainName(const std::string& name, const std::string& otherwise) {
    const bool plain = !name.empty() && name.size() <= 200 && name[0] != '.' &&
                       name.find_first_of(std::string("/\\:\0", 4)) == std::string::npos;
    return plain ? name : otherwise;
}

// The mappings of both files: this install's, then those only the backup has.
std::string MergedPads(const std::vector<uint8_t>& here, const std::vector<uint8_t>& backup) {
    std::string merged(here.begin(), here.end());
    if (!merged.empty() && merged.back() != '\n') merged += '\n';
    std::set<std::string> known;
    std::string line;
    for (std::istringstream lines(merged); std::getline(lines, line);) known.insert(line);
    for (std::istringstream lines(std::string(backup.begin(), backup.end())); std::getline(lines, line);)
        if (!line.empty() && known.insert(line).second) merged += line + "\n";
    return merged;
}

bool ReadConfig(const fs::path& directory, json& config) {
    std::vector<uint8_t> data;
    if (!ReadFile(directory / "diaulos.cfg.json", data, kMaxSize)) return false;
    config = json::parse(data.begin(), data.end());
    return config.is_object();
}
} // namespace

bool Create(const fs::path& directory, const std::string& favorites, std::string& exported, std::string& error) {
    try {
        json config;
        if (!ReadConfig(directory, config)) {
            error = Unreadable();
            return false;
        }
        json saves = json::array(), carts = json::object();
        // false: the file is there but cannot be backed up. Better no backup than one that lacks a save unnoticed.
        const auto add = [&](const std::string& slot, const fs::path& path, bool stadium) {
            std::error_code ec;
            if (path.empty() || !fs::exists(path, ec)) return true;
            std::vector<uint8_t> data, normalized;
            std::map<std::string, std::vector<uint8_t>> side;
            bool ok = ReadFile(path, data, kSaveLimit);
            if (ok && stadium) {
                ok = Port::NormalizeStadiumSave(data, normalized, error);
                data = std::move(normalized);
                ReadSide(path, side);
            }
            if (!ok) {
                error = TrF("The save {0} could not be read, so no backup was made.", Port::PathUtf8(path.filename()));
                return false;
            }
            json entry = { { "slot", slot }, { "name", Port::PathUtf8(path.filename()) }, { "data", Encode(data) },
                           { "side", json::object() } };
            for (const auto& [suffix, bytes] : side) entry["side"][suffix] = Encode(bytes);
            saves.push_back(std::move(entry));
            return true;
        };
        const std::string main = Text(config, kSaveKey);
        if (!add(kStadium, Resolved(main.empty() ? "saves/diaulos.flash" : main, directory), true)) return false;
        for (int i = 1; i <= 4; i++) {
            const std::string slot = "gb" + std::to_string(i), rom = Text(config, GbKey(i, "Rom"));
            const std::string save = Text(config, GbKey(i, "Save"));
            fs::path path = Resolved(save, directory);
            if (save.empty() && !rom.empty()) path = Resolved(rom, directory).replace_extension(".sav");
            if (!add(slot, path, false)) return false;
            if (!rom.empty()) carts[slot] = CartHeader(Resolved(rom, directory));
        }

        char created[32] = "";
        const std::time_t now = std::time(nullptr);
        if (const std::tm* local = std::localtime(&now)) std::strftime(created, sizeof created, "%Y-%m-%d %H:%M", local);
        std::vector<uint8_t> pads; // mappings of controllers SDL does not know
        ReadFile(directory / kPads, pads, kSaveLimit);
        const json pack = { { "format", kFormat }, { "version", kVersion }, { "created", created }, { "config", config },
                            { "carts", carts }, { "saves", saves }, { "favorites", favorites },
                            { "pads", Encode(pads) } };
        const std::string text = pack.dump(1);
        const auto path = directory / "exports" / "diaulos-ds-backup.json"; // (only the newest is kept here)
        std::error_code ec;
        fs::remove(path, ec);
        if (!Port::WriteProtectedSave(path, reinterpret_cast<const uint8_t*>(text.data()), text.size(), error)) return false;
        exported = Port::PathUtf8(path);
        return true;
    } catch (const std::exception&) {
        error = Unreadable();
        return false;
    }
}

bool Read(const fs::path& file, Pack& pack, std::string& error) {
    pack = {};
    error = Damaged();
    try {
        std::vector<uint8_t> text;
        if (!ReadFile(file, text, kMaxSize)) return false;
        const json all = json::parse(text.begin(), text.end());
        if (!all.is_object() || all.value("format", "") != kFormat) return false;
        if (all.at("version").get<int>() > kVersion) {
            error = Tr("This backup comes from a newer version of Diaulos DS. Update the app first.");
            return false;
        }
        const json& config = all.at("config");
        if (!config.is_object() || !config.contains("CVars") || !config.at("CVars").is_object()) return false;
        pack.config = config.dump();
        pack.created = all.at("created").get<std::string>().substr(0, 32);
        pack.carts = all.at("carts").get<std::map<std::string, std::string>>();
        pack.hasFavorites = all.contains("favorites");
        if (pack.hasFavorites) pack.favorites = all.at("favorites").get<std::string>();
        pack.pads = Decode(all.value("pads", ""));
        for (const json& entry : all.at("saves")) {
            Save save;
            save.slot = entry.at("slot").get<std::string>();
            save.data = Decode(entry.at("data").get<std::string>());
            const bool stadium = save.slot == kStadium;
            const bool gb = save.slot.size() == 3 && save.slot.rfind("gb", 0) == 0 && save.slot[2] >= '1' && save.slot[2] <= '4';
            if ((!stadium && !gb) || save.data.empty()) return false;
            save.name = PlainName(entry.at("name").get<std::string>(), stadium ? "diaulos.flash" : "gameboy.sav");
            if (stadium) {
                std::vector<uint8_t> normalized;
                std::string unused;
                if (!Port::NormalizeStadiumSave(save.data, normalized, unused)) return false;
                save.data = std::move(normalized);
                for (const char* suffix : kSides)
                    if (entry.at("side").contains(suffix))
                        save.side[suffix] = Decode(entry.at("side").at(suffix).get<std::string>());
            }
            for (const Save& other : pack.saves)
                if (other.slot == save.slot) return false;
            pack.saves.push_back(std::move(save));
        }
    } catch (const std::exception&) {
        return false;
    }
    error.clear();
    return true;
}

bool Restore(const Pack& pack, const fs::path& directory, std::string& error) {
    fs::path folder;
    std::error_code ec;
    try {
        json config = json::parse(pack.config), current;
        if (!ReadConfig(directory, current)) current = json::object();
        const auto set = [&](const std::string& key, const json& value) { config[Pointer(key)] = value; };
        const auto keepCurrent = [&](const std::string& key) { // what belongs to this install or device
            const auto at = Pointer(key);
            if (current.contains(at)) config[at] = current.at(at);
            else {
                // with the groups this leaves empty: Ship::Config cannot store an empty group next to later settings
                for (auto gone = at; gone.back() != "CVars" && config.contains(gone); gone = gone.parent_pointer()) {
                    if (gone != at && !config.at(gone).empty()) break;
                    config[gone.parent_pointer()].erase(gone.back());
                }
            }
        };
        if (current.contains("Window")) config["Window"] = current["Window"];
        else config.erase("Window");
        keepCurrent("gLauncher.Renderer");
        keepCurrent("gPort.Graphics.TunePending");

        // ROMs are not in the backup: the file the backup names if this install has it, else the one
        // chosen here, else none.
        for (const std::string key : { "gLauncher.Rom", "gLauncher.LanguageRom" }) {
            const std::string here = Text(current, key);
            if (!Exists(Text(config, key), directory)) set(key, Exists(here, directory) ? here : "");
        }

        const auto saves = directory / "saves";
        fs::create_directories(saves, ec);
        for (int n = 1; n <= 10000 && folder.empty(); n++) {
            const auto candidate = saves / ("restored-" + std::to_string(n));
            if (fs::create_directory(candidate, ec)) folder = candidate;
            else if (ec) break;
        }
        if (folder.empty()) {
            error = TrF("Cannot create folder: {0}", Port::PathUtf8(saves));
            return false;
        }
        const auto fail = [&] {
            fs::remove_all(folder, ec); // (only this restore's copies)
            return false;
        };
        std::map<std::string, std::string> stored;
        for (const Save& save : pack.saves) {
            const auto path = folder / save.slot / fs::u8path(save.name);
            if (!Port::WriteProtectedSave(path, save.data.data(), save.data.size(), error)) return fail();
            for (const auto& [suffix, data] : save.side)
                if (!Port::WriteProtectedSave(fs::u8path(Port::PathUtf8(path) + suffix), data.data(), data.size(), error)) return fail();
            stored[save.slot] = Port::StoreLauncherPath(Port::PathUtf8(path), directory);
        }
        if (stored.count(kStadium)) set(kSaveKey, stored[kStadium]);
        else keepCurrent(kSaveKey); // (not in the backup: this install's stays)
        // Game Boy saves only go with their own cartridge. Without its ROM the slot is off and keeps the save for when
        // the ROM is loaded again.
        for (int i = 1; i <= 4; i++) {
            const std::string slot = "gb" + std::to_string(i);
            std::string rom;
            const auto cart = pack.carts.find(slot);
            if (cart != pack.carts.end() && !cart->second.empty()) {
                std::vector<std::string> candidates = { Text(config, GbKey(i, "Rom")) };
                for (int j = 1; j <= 4; j++) candidates.push_back(Text(current, GbKey(j, "Rom")));
                for (const std::string& candidate : candidates)
                    if (rom.empty() && Exists(candidate, directory) && CartHeader(Resolved(candidate, directory)) == cart->second)
                        rom = candidate;
            }
            if (rom.empty()) set(GbKey(i, "Enabled"), 0);
            set(GbKey(i, "Rom"), rom);
            set(GbKey(i, "Save"), stored.count(slot) ? stored[slot] : "");
        }

        std::vector<uint8_t> pads;
        ReadFile(directory / kPads, pads, kSaveLimit);
        const std::string merged = MergedPads(pads, pack.pads);
        if (merged.size() > pads.size() &&
            !Port::WriteProtectedSave(directory / kPads, reinterpret_cast<const uint8_t*>(merged.data()), merged.size(), error))
            return fail();

        const std::string text = config.dump(4);
        if (!Port::WriteProtectedSave(directory / "diaulos.cfg.json", reinterpret_cast<const uint8_t*>(text.data()), text.size(), error))
            return fail();
        return true;
    } catch (const std::exception&) {
        if (!folder.empty()) fs::remove_all(folder, ec);
        error = Damaged();
        return false;
    }
}
} // namespace DsBackup
