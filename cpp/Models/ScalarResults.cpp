#include "ScalarResults.h"
#include <stdexcept>

ScalarResults::~ScalarResults() = default;

std::optional<ScalarResult> ScalarResults::operator[](const std::string& tradeId) const {
    std::lock_guard<std::mutex> lock(mutex_); // Safe read

    auto resultIt = results_.find(tradeId);
    auto errorIt = errors_.find(tradeId);

    bool hasResult = (resultIt != results_.end());
    bool hasError = (errorIt != errors_.end());

    if (!hasResult && !hasError) {
        return std::nullopt;
    }

    std::optional<double> priceResult;
    if (hasResult) priceResult = resultIt->second;

    std::optional<std::string> error;
    if (hasError) error = errorIt->second;

    return ScalarResult(tradeId, priceResult, error);
}

bool ScalarResults::containsTrade(const std::string& tradeId) const {
    std::lock_guard<std::mutex> lock(mutex_);

    // O(logN) on std::map::find, very performant at scale
    return results_.find(tradeId) != results_.end() || errors_.find(tradeId) != errors_.end();
}

void ScalarResults::addResult(const std::string& tradeId, double result) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    // containsTrade logic INLINED to prevent deadlock (std::mutex is not recursive)
    if (results_.find(tradeId) == results_.end() && errors_.find(tradeId) == errors_.end()) {
        tradeIds_.push_back(tradeId);
    }

    // NOTE: behaviour silently overwrites results_/errors_ information for said tradeID if duplicate id exists
    // Line already existed before modification so going to assume is intended behaviour
    results_[tradeId] = result;
}

void ScalarResults::addError(const std::string& tradeId, const std::string& error) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (results_.find(tradeId) == results_.end() && errors_.find(tradeId) == errors_.end()) {
        tradeIds_.push_back(tradeId);
    }
    
    errors_[tradeId] = error;
}

/* Iterator only needs to track to track the std::vector::const_iterator, 
    complexity outsourced to standard library, operator overloading delegated to 
    header file (implicit inlining & zero overhead inlining)
*/
