#include "ScalarResults.h"
#include <stdexcept>

ScalarResults::~ScalarResults() = default;

std::optional<ScalarResult> ScalarResults::operator[](const std::string& tradeId) const {
    if (!containsTrade(tradeId)) {
        return std::nullopt;
    }

    std::optional<double> priceResult = std::nullopt;
    std::optional<std::string> error = std::nullopt;

    auto resultIt = results_.find(tradeId);
    if (resultIt != results_.end()) {
        priceResult = resultIt->second;
    }

    auto errorIt = errors_.find(tradeId);
    if (errorIt != errors_.end()) {
        error = errorIt->second;
    }

    return ScalarResult(tradeId, priceResult, error);
}

bool ScalarResults::containsTrade(const std::string& tradeId) const {
    return results_.find(tradeId) != results_.end() || errors_.find(tradeId) != errors_.end();
}

void ScalarResults::addResult(const std::string& tradeId, double result) {
    if (!containsTrade(tradeId)) { // O(logN) on std::map::find, very performant at scale
        tradeIds_.push_back(tradeId);
    }
    
    // NOTE: behaviour silently overwrites results_/errors_ information for said tradeID if duplicate id exists
    // Line already existed before modification so going to assume is intended behaviour
    results_[tradeId] = result;
}

void ScalarResults::addError(const std::string& tradeId, const std::string& error) {
    if (!containsTrade(tradeId)) {
        tradeIds_.push_back(tradeId);
    }
    errors_[tradeId] = error;
}

/* Iterator only needs to track to track the std::vector::const_iterator, 
    complexity outsourced to standard library, operator overloading delegated to 
    header file (implicit inlining & zero overhead inlining)
*/
