#include "core/ProfileManager.hpp"

#include <fstream>
#include <sstream>

#include <nlohmann/json.hpp>

namespace remapper {

    namespace {

        using Json = nlohmann::ordered_json;

        ParseResult Fail(std::string message) {
            return ParseResult{ std::nullopt, std::move(message) };
        }

    }  // namespace

    ParseResult ParseProfile(std::string_view text) {
        Json root = Json::parse(text, nullptr, /*allow_exceptions=*/false);
        if (root.is_discarded() || !root.is_object()) {
            return Fail("Plik nie jest poprawnym obiektem JSON.");
        }

        try {
            MappingProfile profile;

            if (!root.contains("schemaVersion")) {
                return Fail("Brak pola 'schemaVersion'.");
            }
            profile.schemaVersion = root.at("schemaVersion").get<int>();
            profile.game = root.value("game", std::string{});

            const auto controllerName = root.value("controller", std::string{});
            const auto controller = ControllerTypeFromString(controllerName);
            if (!controller) {
                return Fail("Nieznany kontroler: '" + controllerName + "'.");
            }
            profile.controller = *controller;

            if (!root.contains("mappings") || !root.at("mappings").is_array()) {
                return Fail("Brak listy 'mappings'.");
            }

            for (const auto& item : root.at("mappings")) {
                const auto inputName = item.value("input", std::string{});
                const auto outputName = item.value("output", std::string{});

                const auto input = ButtonFromString(inputName);
                if (!input) {
                    return Fail("Nieznany przycisk wejściowy: '" + inputName + "'.");
                }
                const auto output = ButtonFromString(outputName);
                if (!output) {
                    return Fail("Nieznany przycisk wyjściowy: '" + outputName + "'.");
                }

                profile.mappings.push_back({ *input, *output, item.value("enabled", true) });
            }

            return ParseResult{ std::move(profile), {} };
        }
        catch (const Json::exception& e) {
            return Fail(std::string("Błędny format profilu: ") + e.what());
        }
    }

    std::string SerializeProfile(const MappingProfile& profile) {
        Json root;
        root["schemaVersion"] = profile.schemaVersion;
        root["game"] = profile.game;
        root["controller"] = std::string(ToString(profile.controller));

        Json mappings = Json::array();
        for (const auto& rule : profile.mappings) {
            Json item;
            item["input"] = std::string(ToString(rule.input));
            item["output"] = std::string(ToString(rule.output));
            item["enabled"] = rule.enabled;
            mappings.push_back(std::move(item));
        }
        root["mappings"] = std::move(mappings);

        return root.dump(2);
    }

    ParseResult LoadProfile(const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file) {
            return Fail("Nie można otworzyć pliku: " + path.string());
        }
        std::ostringstream buffer;
        buffer << file.rdbuf();
        return ParseProfile(buffer.str());
    }

    bool SaveProfile(const MappingProfile& profile, const std::filesystem::path& path,
        std::string& error) {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file) {
            error = "Nie można zapisać pliku: " + path.string();
            return false;
        }
        file << SerializeProfile(profile) << '\n';
        if (!file) {
            error = "Błąd zapisu do pliku: " + path.string();
            return false;
        }
        return true;
    }

}  // namespace remapper