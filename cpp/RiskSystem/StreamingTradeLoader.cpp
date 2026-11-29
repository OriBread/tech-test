#include "StreamingTradeLoader.h"
#include "../Loaders/BondTradeLoader.h"
#include "../Loaders/FxTradeLoader.h"
#include "PricingConfigLoader.h"

#include "../Pricers/GovBondPricingEngine.h"
#include "../Pricers/CorpBondPricingEngine.h"
#include "../Pricers/FxPricingEngine.h"

#include <stdexcept>
#include <memory>

std::vector<std::unique_ptr<ITradeLoader>> StreamingTradeLoader::getTradeLoaders() {
    std::vector<std::unique_ptr<ITradeLoader>> loaders;
    
    std::unique_ptr<BondTradeLoader> bondLoader = std::make_unique<BondTradeLoader>();
    bondLoader->setDataFile("TradeData/BondTrades.dat");
    loaders.push_back(std::move(bondLoader));
    
    std::unique_ptr<FxTradeLoader> fxLoader = std::make_unique<FxTradeLoader>();
    fxLoader->setDataFile("TradeData/FxTrades.dat");
    loaders.push_back(std::move(fxLoader));
    
    return loaders;
}

void StreamingTradeLoader::loadPricers() {
    // In a larger production system, would be better to decouple loadPricers() (from here & serial pricer) into a dedicated factory for DRY and SRP, duplicated for simplicity here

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

void StreamingTradeLoader::loadAndPrice(IScalarResultReceiver* resultReceiver) {
    // IPricingEngine unique_ptr automatically destroys engines here, protects against loadPricers() exception or StreamingTradeLoader destruction
    if (pricers_.empty()) {
        loadPricers();
    }

    std::vector<std::unique_ptr<ITradeLoader>> loaders = getTradeLoaders();
    for (auto& loader : loaders) { // unique_ptr copy constructor deleted, 
        // stream trades one by one
        loader->streamTrades([this, resultReceiver](std::unique_ptr<ITrade> trade) {
            auto it = pricers_.find(trade->getTradeType());
            
            if (it != pricers_.end()) {
                // .get() to safely extract raw pointer for legacy price() API
                it->second->price(trade.get(), resultReceiver);
            } else {
                resultReceiver->addError(trade->getTradeId(), "No Pricing Engine available for this trade type");
            }
            // ITrade unique_ptr automatically destroys trade here, protects against price() exception
        });
        // ITradeLoader unique_ptr automatically destroys loader here, protects against streamTrade() exception 
    }
}
