#include "ParallelPricer.h"
#include <stdexcept>

void ParallelPricer::loadPricers() {
    pricers_.clear();


    PricingConfigLoader pricingConfigLoader;
    pricingConfigLoader.setConfigFile("./PricingConfig/PricingEngines.xml");
    PricingEngineConfig pricerConfig = pricingConfigLoader.loadConfig();
    
    for (const auto& configItem : pricerConfig) {
        const std::string& tradeType = configItem.getTradeType();
        const std::string& typeName = configItem.getTypeName();

        std::unique_ptr<IPricingEngine> engine = nullptr;

        if (typeName.find("GovBondPricingEngine") != std::string::npos) {
            engine = std::make_unique<GovBondPricingEngine>();
        } else if (typeName.find("CorpBondPricingEngine") != std::string::npos) {
            engine = std::make_unique<CorpBondPricingEngine>();
        } else if (typeName.find("FxPricingEngine") != std::string::npos) {
            engine = std::make_unique<FxPricingEngine>();
        }
        
        if (engine) {
            pricers_[tradeType] = std::move(engine);
        }
    }
}

void ParallelPricer::price(const std::vector<std::vector<ITrade*>>& tradeContainers, 
                           IScalarResultReceiver* resultReceiver) {
    if (pricers_.empty()) {
        loadPricers();
    }

    std::vector<std::future<void>> futures;

    for (const auto& tradeContainer : tradeContainers) {
        for (ITrade* trade : tradeContainer) {
            // capturing 'trade' is safe because the caller owns trade memory and guarantees it outlives the function call
            futures.push_back(std::async(std::launch::async, [this, trade, resultReceiver]() {
                std::string tradeType = trade->getTradeType();
                auto it = pricers_.find(tradeType);

                if (it != pricers_.end()) {
                    // INCORRECT ARCHITECTURE: 
                    // parallel pricer isn't granular enough to minimise critical section
                    // resultMutex_ does not help at all, locking it here serialises the exeuction due to artificial delay from sleep
                    // handle thread saefty internally by ScalarResults to allow for true concurrent computation.
                    // std::lock_guard<std::mutex> lock(resultMutex_);
                    it->second->price(trade, resultReceiver);
                } else {
                    // std::lock_guard<std::mutex> lock(resultMutex_);
                    resultReceiver->addError(trade->getTradeId(), "No Pricing Engine available for this trade type");
                }
            }));
        }
    }

    // Block and wait for all pricing tasks to complete
    for (auto& future : futures) {
        future.get(); // .get() re-throws any exceptions that occured inside the threads so errors aren't silently swallowed
    }
}
