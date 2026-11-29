#ifndef STREAMINGTRADELOADER_H
#define STREAMINGTRADELOADER_H

#include "../Loaders/ITradeLoader.h"
#include "../Models/ITrade.h"
#include "../Models/IScalarResultReceiver.h"
#include "../Models/IPricingEngine.h"
#include <vector>
#include <map>
#include <string>
#include <memory>

class StreamingTradeLoader {
private:
    std::map<std::string, std::unique_ptr<IPricingEngine>> pricers_;
    
    std::vector<std::unique_ptr<ITradeLoader>> getTradeLoaders();
    void loadPricers();
    
public:
    // Allow for Rule of 0 by using unique_ptr
    ~StreamingTradeLoader() = default;
    
    void loadAndPrice(IScalarResultReceiver* resultReceiver);
};

#endif // STREAMINGTRADELOADER_H
