#pragma once



#include "src/storage/instruments/iinstrumentsstorage.h"
#include "src/widgets/tablemodels/portfoliotreemodel/iportfoliotreemodel.h"



class IPortfolioTreeModelFactory
{
public:
    IPortfolioTreeModelFactory()          = default;
    virtual ~IPortfolioTreeModelFactory() = default;

    IPortfolioTreeModelFactory(const IPortfolioTreeModelFactory& another)            = delete;
    IPortfolioTreeModelFactory& operator=(const IPortfolioTreeModelFactory& another) = delete;

    virtual IPortfolioTreeModel* newInstance(IInstrumentsStorage* instrumentsStorage, QObject* parent) const = 0;
};
