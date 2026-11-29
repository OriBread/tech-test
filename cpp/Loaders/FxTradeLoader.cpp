#include "FxTradeLoader.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <ctime>
#include <iomanip>
#include <chrono>
#include <memory>

FxTrade* FxTradeLoader::createTradeFromLine(const std::string& line) {
    std::vector<std::string> items;
    std::stringstream ss(line);
    std::string item;

    // std::getline accepts only char for separator, ¬ is 2 bytes
    size_t start = 0;
    size_t end = line.find(separator);
    while (end != std::string::npos) {
        items.push_back(line.substr(start, end - start));
        start = end + separator.length();
        end = line.find(separator, start);
    }
    items.push_back(line.substr(start));
    
    if (items.size() < 9) {
        throw std::runtime_error("Invalid line format");
    }

    const std::string& tradeId = items[8];
    std::string tradeType;

    if (tradeId.find("SPOT") == 0) {
        tradeType = FxTrade::FxSpotTradeType;
    } else if (tradeId.find("FWD") == 0) {
        tradeType = FxTrade::FxForwardTradeType;
    } else {
        throw std::runtime_error("Unknown FX trade type for TradeID: " + tradeId);
    }

    std::unique_ptr<FxTrade> trade(new FxTrade(tradeId, tradeType));

    std::tm tm = {};
    std::istringstream dateStream(items[1]);
    dateStream >> std::get_time(&tm, "%Y-%m-%d");
    auto timePoint = std::chrono::system_clock::from_time_t(std::mktime(&tm));
    trade->setTradeDate(timePoint);

    trade->setInstrument(items[2] + items[3]);
    trade->setNotional(std::stod(items[4]));
    trade->setRate(std::stod(items[5]));

    std::tm valueTm = {};
    std::istringstream valueDateStream(items[6]);
    valueDateStream >> std::get_time(&valueTm, "%Y-%m-%d");
    auto valueTimePoint = std::chrono::system_clock::from_time_t(std::mktime(&valueTm));
    trade->setValueDate(valueTimePoint);

    trade->setCounterparty(items[7]);

    return trade.release();
}

void FxTradeLoader::loadTradesFromFile(const std::string& filename, TradeList& tradeList) {
    if (filename.empty()) {
        throw std::invalid_argument("Filename cannot be null");
    }

    std::ifstream stream(filename);
    if (!stream.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    int lineCount = 0;
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3); // strip UTF-8 BOM (only the first line has one)

        // Skip on known tokens
        if (line.find("FxTrades") == 0 || line.find("Type") == 0 || line.find("END") == 0) {
            continue;
        } 

        tradeList.add(createTradeFromLine(line));
        lineCount++;
    }
}

std::vector<ITrade*> FxTradeLoader::loadTrades() {
    FxTradeList tradeList;
    loadTradesFromFile(dataFile_, tradeList);

    std::vector<ITrade*> result;
    for (size_t i = 0; i < tradeList.size(); ++i) {
        result.push_back(tradeList[i]);
    }
    return result;
}

void FxTradeLoader::streamTrades(std::function<void(std::unique_ptr<ITrade>)> onTrade) {
    std::string filename = getDataFile();
    if (filename.empty()) {
        throw std::invalid_argument("Filename cannot be empty");
    }

    std::ifstream stream(filename);
    if (!stream.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3); // strip UTF-8 BOM (only the first line has one)
        if (line.empty()) continue;

        if (line.find("FxTrades") == 0 || line.find("Type") == 0 || line.find("END") == 0) {
            continue;
        } 

        std::unique_ptr<ITrade> trade (createTradeFromLine(line));
        if (trade) {
            onTrade(std::move(trade));
        }
    }
}

std::string FxTradeLoader::getDataFile() const {
    return dataFile_;
}

void FxTradeLoader::setDataFile(const std::string& file) {
    dataFile_ = file;
}


