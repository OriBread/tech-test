#include "StreamingTradeLoader.h"
#include "../Loaders/BondTradeLoader.h"
#include "../Loaders/FxTradeLoader.h"
#include "PricingConfigLoader.h"

#include "../Pricers/GovBondPricingEngine.h"
#include "../Pricers/CorpBondPricingEngine.h"
#include "../Pricers/FxPricingEngine.h"

#include <stdexcept>
#include <memory>

std::vector<ITradeLoader*> StreamingTradeLoader::getTradeLoaders() {
    std::vector<ITradeLoader*> loaders;
    
    BondTradeLoader* bondLoader = new BondTradeLoader();
    bondLoader->setDataFile("TradeData/BondTrades.dat");
    loaders.push_back(bondLoader);
    
    FxTradeLoader* fxLoader = new FxTradeLoader();
    fxLoader->setDataFile("TradeData/FxTrades.dat");
    loaders.push_back(fxLoader);
    
    return loaders;
}

void StreamingTradeLoader::loadPricers() {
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

StreamingTradeLoader::~StreamingTradeLoader() {
    
}

void StreamingTradeLoader::loadAndPrice(IScalarResultReceiver* resultReceiver) {
    throw std::runtime_error("Not implemented");
}
