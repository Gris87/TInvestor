#pragma once



#include "src/widgets/decisionmakerwidget/idecisionmakerwidget.h"

#include "src/config/decisions/decisionmakerconfigwidget/idecisionmakerconfigwidgetfactory.h"
#include "src/utils/filedialog/ifiledialogfactory.h"
#include "src/utils/messagebox/imessageboxutils.h"
#include "src/utils/settingseditor/isettingseditor.h"
#include "src/widgets/accountchartwidget/iaccountchartwidgetfactory.h"
#include "src/widgets/logsfilterwidget/ilogsfilterwidgetfactory.h"
#include "src/widgets/logstablewidget/ilogstablewidgetfactory.h"
#include "src/widgets/operationstablewidget/ioperationstablewidgetfactory.h"
#include "src/widgets/portfoliotreewidget/iportfoliotreewidgetfactory.h"



struct DecisionMakerWidgetFactoryNewInstanceArgsMore15
{
    explicit DecisionMakerWidgetFactoryNewInstanceArgsMore15(
        IOperationsTableWidgetFactory*     _operationsTableWidgetFactory,
        IAccountChartWidgetFactory*        _accountChartWidgetFactory,
        ILogsFilterWidgetFactory*          _logsFilterWidgetFactory,
        ILogsTableWidgetFactory*           _logsTableWidgetFactory,
        IDecisionMakerConfigWidgetFactory* _decisionMakerConfigWidgetFactory,
        IBuyDecision1ConfigWidgetFactory*  _buyDecision1ConfigWidgetFactory,
        IBuyDecision2ConfigWidgetFactory*  _buyDecision2ConfigWidgetFactory,
        IBuyDecision3ConfigWidgetFactory*  _buyDecision3ConfigWidgetFactory,
        IBuyDecision4ConfigWidgetFactory*  _buyDecision4ConfigWidgetFactory,
        IBuyDecision5ConfigWidgetFactory*  _buyDecision5ConfigWidgetFactory,
        IBuyDecision6ConfigWidgetFactory*  _buyDecision6ConfigWidgetFactory,
        IBuyDecision7ConfigWidgetFactory*  _buyDecision7ConfigWidgetFactory,
        IBuyDecision8ConfigWidgetFactory*  _buyDecision8ConfigWidgetFactory,
        ISellDecision1ConfigWidgetFactory* _sellDecision1ConfigWidgetFactory,
        ISellDecision2ConfigWidgetFactory* _sellDecision2ConfigWidgetFactory,
        ISellDecision3ConfigWidgetFactory* _sellDecision3ConfigWidgetFactory,
        ISellDecision4ConfigWidgetFactory* _sellDecision4ConfigWidgetFactory,
        IPortfolioTreeWidgetFactory*       _portfolioTreeWidgetFactory,
        IOperationsTableModelFactory*      _operationsTableModelFactory,
        ILogsTableModelFactory*            _logsTableModelFactory,
        IPortfolioTreeModelFactory*        _portfolioTreeModelFactory,
        IFileDialogFactory*                _fileDialogFactory,
        IInstrumentsStorage*               _instrumentsStorage,
        IMessageBoxUtils*                  _messageBoxUtils,
        IConfig*                           _config,
        IConfig*                           _configForSimulation,
        ISettingsEditor*                   _settingsEditor,
        bool                               _autoPilot
    ) :
        operationsTableWidgetFactory(_operationsTableWidgetFactory),
        accountChartWidgetFactory(_accountChartWidgetFactory),
        logsFilterWidgetFactory(_logsFilterWidgetFactory),
        logsTableWidgetFactory(_logsTableWidgetFactory),
        decisionMakerConfigWidgetFactory(_decisionMakerConfigWidgetFactory),
        buyDecision1ConfigWidgetFactory(_buyDecision1ConfigWidgetFactory),
        buyDecision2ConfigWidgetFactory(_buyDecision2ConfigWidgetFactory),
        buyDecision3ConfigWidgetFactory(_buyDecision3ConfigWidgetFactory),
        buyDecision4ConfigWidgetFactory(_buyDecision4ConfigWidgetFactory),
        buyDecision5ConfigWidgetFactory(_buyDecision5ConfigWidgetFactory),
        buyDecision6ConfigWidgetFactory(_buyDecision6ConfigWidgetFactory),
        buyDecision7ConfigWidgetFactory(_buyDecision7ConfigWidgetFactory),
        buyDecision8ConfigWidgetFactory(_buyDecision8ConfigWidgetFactory),
        sellDecision1ConfigWidgetFactory(_sellDecision1ConfigWidgetFactory),
        sellDecision2ConfigWidgetFactory(_sellDecision2ConfigWidgetFactory),
        sellDecision3ConfigWidgetFactory(_sellDecision3ConfigWidgetFactory),
        sellDecision4ConfigWidgetFactory(_sellDecision4ConfigWidgetFactory),
        portfolioTreeWidgetFactory(_portfolioTreeWidgetFactory),
        operationsTableModelFactory(_operationsTableModelFactory),
        logsTableModelFactory(_logsTableModelFactory),
        portfolioTreeModelFactory(_portfolioTreeModelFactory),
        fileDialogFactory(_fileDialogFactory),
        instrumentsStorage(_instrumentsStorage),
        messageBoxUtils(_messageBoxUtils),
        config(_config),
        configForSimulation(_configForSimulation),
        settingsEditor(_settingsEditor),
        autoPilot(_autoPilot)
    {
    }

    bool operator==(const DecisionMakerWidgetFactoryNewInstanceArgsMore15& another) const = default;

    IOperationsTableWidgetFactory*     operationsTableWidgetFactory;
    IAccountChartWidgetFactory*        accountChartWidgetFactory;
    ILogsFilterWidgetFactory*          logsFilterWidgetFactory;
    ILogsTableWidgetFactory*           logsTableWidgetFactory;
    IDecisionMakerConfigWidgetFactory* decisionMakerConfigWidgetFactory;
    IBuyDecision1ConfigWidgetFactory*  buyDecision1ConfigWidgetFactory;
    IBuyDecision2ConfigWidgetFactory*  buyDecision2ConfigWidgetFactory;
    IBuyDecision3ConfigWidgetFactory*  buyDecision3ConfigWidgetFactory;
    IBuyDecision4ConfigWidgetFactory*  buyDecision4ConfigWidgetFactory;
    IBuyDecision5ConfigWidgetFactory*  buyDecision5ConfigWidgetFactory;
    IBuyDecision6ConfigWidgetFactory*  buyDecision6ConfigWidgetFactory;
    IBuyDecision7ConfigWidgetFactory*  buyDecision7ConfigWidgetFactory;
    IBuyDecision8ConfigWidgetFactory*  buyDecision8ConfigWidgetFactory;
    ISellDecision1ConfigWidgetFactory* sellDecision1ConfigWidgetFactory;
    ISellDecision2ConfigWidgetFactory* sellDecision2ConfigWidgetFactory;
    ISellDecision3ConfigWidgetFactory* sellDecision3ConfigWidgetFactory;
    ISellDecision4ConfigWidgetFactory* sellDecision4ConfigWidgetFactory;
    IPortfolioTreeWidgetFactory*       portfolioTreeWidgetFactory;
    IOperationsTableModelFactory*      operationsTableModelFactory;
    ILogsTableModelFactory*            logsTableModelFactory;
    IPortfolioTreeModelFactory*        portfolioTreeModelFactory;
    IFileDialogFactory*                fileDialogFactory;
    IInstrumentsStorage*               instrumentsStorage;
    IMessageBoxUtils*                  messageBoxUtils;
    IConfig*                           config;
    IConfig*                           configForSimulation;
    ISettingsEditor*                   settingsEditor;
    bool                               autoPilot;
};



class IDecisionMakerWidgetFactory
{
public:
    IDecisionMakerWidgetFactory()          = default;
    virtual ~IDecisionMakerWidgetFactory() = default;

    IDecisionMakerWidgetFactory(const IDecisionMakerWidgetFactory& another)            = delete;
    IDecisionMakerWidgetFactory& operator=(const IDecisionMakerWidgetFactory& another) = delete;

    virtual IDecisionMakerWidget*
    newInstance(const DecisionMakerWidgetFactoryNewInstanceArgsMore15& args, QWidget* parent) const = 0;
};
