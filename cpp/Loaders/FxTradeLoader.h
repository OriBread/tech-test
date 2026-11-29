#ifndef FXTRADELOADER_H
#define FXTRADELOADER_H

#include "ITradeLoader.h"
#include "../Models/FxTrade.h"
#include "../Models/FxTradeList.h"
#include <string>
#include <string_view>
#include <vector>
#include <memory> 

class FxTradeLoader : public ITradeLoader {
private:
    static constexpr std::string_view separator = "¬";
    std::string dataFile_;

    FxTrade* createTradeFromLine(const std::string& line);
    void loadTradesFromFile(const std::string& filename, TradeList& tradelist);
    
public:
    std::vector<ITrade*> loadTrades() override;
    void streamTrades(std::function<void(std::unique_ptr<ITrade>)> onTrade) override;
    std::string getDataFile() const override;
    void setDataFile(const std::string& file) override;
};

#endif // FXTRADELOADER_H

