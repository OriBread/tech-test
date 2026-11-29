#ifndef ITRADELOADER_H
#define ITRADELOADER_H

#include "../Models/ITrade.h"
#include "../Models/TradeList.h"
#include <vector>
#include <string>
#include <functional>
#include <memory>

class ITradeLoader {  
protected:
    virtual ITrade* createTradeFromLine(const std::string& line) = 0;
    virtual void loadTradesFromFile(const std::string& filename, TradeList& tradeList) = 0;

public:
    virtual ~ITradeLoader() = default;
    virtual std::vector<ITrade*> loadTrades() = 0;
    virtual std::string getDataFile() const = 0;
    virtual void setDataFile(const std::string& file) = 0;

    // Streaming interface, takes a callback that consumes the trade
    virtual void streamTrades(std::function<void(std::unique_ptr<ITrade>)> onTrade) = 0;
};

#endif // ITRADELOADER_H
