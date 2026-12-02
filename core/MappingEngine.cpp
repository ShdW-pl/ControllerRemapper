#include "core/MappingEngine.hpp"

#include <utility>

namespace remapper {

    MappingEngine::MappingEngine(const MappingProfile& profile) : rules_(profile.mappings) {}

    void MappingEngine::SetRules(std::vector<MappingRule> rules) { rules_ = std::move(rules); }

    ButtonSet MappingEngine::Apply(const ButtonSet& physical) const {
        ButtonSet consumed;
        for (const auto& rule : rules_) {
            if (rule.enabled) {
                consumed.set(IndexOf(rule.input));
            }
        }

        ButtonSet result = physical & ~consumed;

        for (const auto& rule : rules_) {
            if (rule.enabled && physical.test(IndexOf(rule.input))) {
                result.set(IndexOf(rule.output));
            }
        }
        return result;
    }

}  // namespace remapper