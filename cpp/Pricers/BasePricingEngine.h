#ifndef BASEPRICINGENGINE_H
#define BASEPRICINGENGINE_H

#include "../Models/IPricingEngine.h"
#include "../Models/ITrade.h"
#include "../Models/IScalarResultReceiver.h"
#include <map>
#include <string>
#include <random>

class BasePricingEngine : public IPricingEngine {
protected:
    BasePricingEngine();
    virtual ~BasePricingEngine() = default;
    
    void price(ITrade* trade, IScalarResultReceiver* resultReceiver) override;
    
public:
    bool isTradeTypeSupported(const std::string& tradeType) const;
    
protected:
    void addSupportedTradeType(const std::string& tradeType);
    int getDelay() const;
    void setDelay(int delay);
    virtual void priceTrade(ITrade* trade, IScalarResultReceiver* resultReceiver);
    virtual double calculateResult();
    
private:
    std::map<std::string, unsigned int> supportedTypes_;
    int delay_;
    
    class Random {
    public:
        Random();
        double nextDouble();
    private:
        static thread_local std::mt19937 gen_; // per-thread: no shared mutable state
        std::uniform_int_distribution<unsigned int> dist_;
    };
    
    Random random_;
    
    static std::map<std::string, std::string>& getTradesToError();
    static std::map<std::string, std::string>& getTradesToWarn();
};

#endif // BASEPRICINGENGINE_H
