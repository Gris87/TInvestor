#include "src/threads/bidirtrading/bidirtradingthread.h"

#include <gtest/gtest.h>

#include "src/config/iconfig_mock.h"
#include "src/grpc/igrpcclient_mock.h"
#include "src/grpc/igrpcretryclient_mock.h"
#include "src/storage/bidirinfos/ibidirinfosstorage_mock.h"
#include "src/storage/instruments/iinstrumentsstorage_mock.h"
#include "src/storage/user/iuserstorage_mock.h"
#include "src/threads/logs/ilogsthread_mock.h"
#include "src/utils/timeutils/itimeutils_mock.h"
#include "src/utils/tradeutils/itradeutils_mock.h"



const char* const RUBLE_UID = "a92e2e25-a698-45cc-a781-167cf465257c";

constexpr qint64 MS_IN_SECOND = 1000LL;
constexpr qint64 ONE_MINUTE   = 60LL * MS_IN_SECOND;



using ::testing::_;
using ::testing::DoubleEq;
using ::testing::FloatEq;
using ::testing::Ge;
using ::testing::InSequence;
using ::testing::Return;
using ::testing::ReturnRef;
using ::testing::StrictMock;



class Test_BiDirTradingThread : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const InSequence seq;

        instrumentsStorageMock = new StrictMock<InstrumentsStorageMock>();
        biDirInfosStorageMock  = new StrictMock<BiDirInfosStorageMock>();
        userStorageMock        = new StrictMock<UserStorageMock>();
        configMock             = new StrictMock<ConfigMock>();
        timeUtilsMock          = new StrictMock<TimeUtilsMock>();
        tradeUtilsMock         = new StrictMock<TradeUtilsMock>();
        grpcClientMock         = new StrictMock<GrpcClientMock>();
        grpcRetryClientMock    = new StrictMock<GrpcRetryClientMock>();
        logsThreadMock         = new StrictMock<LogsThreadMock>();

        stock = new Stock();

        stock->meta.instrumentId = "aaa-aaa";
        stock->meta.turnover     = 1000000;

        EXPECT_CALL(*logsThreadMock, addLog(LOG_LEVEL_DEBUG, QString("aaa-aaa"), QString("But why")));

        thread = new BiDirTradingThread(
            instrumentsStorageMock,
            biDirInfosStorageMock,
            userStorageMock,
            configMock,
            timeUtilsMock,
            tradeUtilsMock,
            grpcClientMock,
            grpcRetryClientMock,
            logsThreadMock,
            "account-id",
            stock,
            BIDIR_MODE_HUGE_BID,
            "But why"
        );
    }

    void TearDown() override
    {
        delete thread;
        delete instrumentsStorageMock;
        delete biDirInfosStorageMock;
        delete userStorageMock;
        delete configMock;
        delete timeUtilsMock;
        delete tradeUtilsMock;
        delete grpcClientMock;
        delete grpcRetryClientMock;
        delete logsThreadMock;
        delete stock;
    }

    void fillWithData(QList<float> data)
    {
        stock->data.clear();

        for (int i = 0; i < data.size(); ++i)
        {
            StockData stockData;

            stockData.timestamp = 1704056400000 + i * ONE_MINUTE;
            stockData.price     = data.at(i);

            stock->data.append(stockData);
        }
    }

    BiDirTradingThread*                 thread;
    StrictMock<InstrumentsStorageMock>* instrumentsStorageMock;
    StrictMock<BiDirInfosStorageMock>*  biDirInfosStorageMock;
    StrictMock<UserStorageMock>*        userStorageMock;
    StrictMock<ConfigMock>*             configMock;
    StrictMock<TimeUtilsMock>*          timeUtilsMock;
    StrictMock<TradeUtilsMock>*         tradeUtilsMock;
    StrictMock<GrpcClientMock>*         grpcClientMock;
    StrictMock<GrpcRetryClientMock>*    grpcRetryClientMock;
    StrictMock<LogsThreadMock>*         logsThreadMock;
    Stock*                              stock;
};



TEST_F(Test_BiDirTradingThread, Test_constructor_and_destructor)
{
}

TEST_F(Test_BiDirTradingThread, Test_run)
{
    const InSequence seq;

    Instruments instruments;
    Instrument  instrument;

    instrument.ticker            = "ABBA";
    instrument.name              = "Abstract Basics";
    instrument.lot               = 1;
    instrument.nominal           = 1.0;
    instrument.pricePrecision    = 2;
    instrument.minPriceIncrement = Quotation(1, 0);

    instruments["aaa-aaa"] = instrument;

    BiDirInfos biDirInfos;

    thread->terminateTrading(true);

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());
    EXPECT_CALL(*userStorageMock, readLock());
    EXPECT_CALL(*userStorageMock, getCommission()).WillOnce(Return(0.04f));
    EXPECT_CALL(*userStorageMock, readUnlock());
    EXPECT_CALL(*logsThreadMock, addLog(LOG_LEVEL_VERBOSE, QString("aaa-aaa"), QString("Reselling completed successfully")));

    thread->run();
}

TEST_F(Test_BiDirTradingThread, Test_terminateThread)
{
    thread->terminateThread(true);
}

TEST_F(Test_BiDirTradingThread, Test_setMode_and_bidirMode)
{
    const InSequence seq;

    ASSERT_EQ(thread->bidirMode(), BIDIR_MODE_HUGE_BID);

    thread->setMode(BIDIR_MODE_HUGE_BID, "Huge bid is on");
    ASSERT_EQ(thread->bidirMode(), BIDIR_MODE_HUGE_BID);

    EXPECT_CALL(*logsThreadMock, addLog(LOG_LEVEL_DEBUG, QString("aaa-aaa"), QString("Huge spread is on")));

    thread->setMode(BIDIR_MODE_HUGE_SPREAD, "Huge spread is on");
    ASSERT_EQ(thread->bidirMode(), BIDIR_MODE_HUGE_SPREAD);
}

TEST_F(Test_BiDirTradingThread, Test_trade)
{
    const InSequence seq;

    Instruments instruments;
    Instrument  instrument;

    instrument.ticker            = "ABBA";
    instrument.name              = "Abstract Basics";
    instrument.lot               = 1;
    instrument.nominal           = 1.0;
    instrument.pricePrecision    = 2;
    instrument.minPriceIncrement = Quotation(1, 0);

    instruments["aaa-aaa"] = instrument;

    BiDirInfos biDirInfos;
    BiDirInfo  biDirInfo;

    biDirInfo.spread     = 0.5f;
    biDirInfo.maxSpread  = 5.0f;
    biDirInfo.minYield   = 0.1f;
    biDirInfo.totalYield = 10.0f;
    biDirInfo.priority   = BIDIR_PRIORITY_NORMAL;

    biDirInfos["aaa-aaa"] = biDirInfo;

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*timeUtilsMock, isWeekend(Ge(1704056400000))).WillOnce(Return(false));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());
    EXPECT_CALL(*userStorageMock, readLock());
    EXPECT_CALL(*userStorageMock, getCommission()).WillOnce(Return(0.04f));
    EXPECT_CALL(*userStorageMock, readUnlock());
    EXPECT_CALL(*grpcClientMock, getOrderBook(QThread::currentThread(), QString("aaa-aaa"), 50)).WillOnce(Return(nullptr));

    ASSERT_EQ(thread->trade(), false);

    const std::shared_ptr<tinkoff::GetOrderBookResponse> getOrderBookResponse(new tinkoff::GetOrderBookResponse());

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*timeUtilsMock, isWeekend(Ge(1704056400000))).WillOnce(Return(false));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());
    EXPECT_CALL(*userStorageMock, readLock());
    EXPECT_CALL(*userStorageMock, getCommission()).WillOnce(Return(0.04f));
    EXPECT_CALL(*userStorageMock, readUnlock());
    EXPECT_CALL(*grpcClientMock, getOrderBook(QThread::currentThread(), QString("aaa-aaa"), 50))
        .WillOnce(Return(getOrderBookResponse));
    EXPECT_CALL(*logsThreadMock, addLog(LOG_LEVEL_VERBOSE, QString("aaa-aaa"), QString("Impossible to continue reselling")));

    ASSERT_EQ(thread->trade(), true);

    tinkoff::Order* bid = getOrderBookResponse->add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask = getOrderBookResponse->add_asks(); // getOrderBookResponse will take ownership

    tinkoff::Quotation* bidPrice  = new tinkoff::Quotation(); // bid will take ownership
    tinkoff::Quotation* askPrice  = new tinkoff::Quotation(); // ask will take ownership
    tinkoff::Quotation* lastPrice = new tinkoff::Quotation(); // getOrderBookResponse will take ownership

    bidPrice->set_units(870);
    bidPrice->set_nano(0);
    askPrice->set_units(905);
    askPrice->set_nano(0);
    lastPrice->set_units(905);
    lastPrice->set_nano(0);

    bid->set_quantity(100);
    bid->set_allocated_price(bidPrice);
    ask->set_quantity(100);
    ask->set_allocated_price(askPrice);

    getOrderBookResponse->set_allocated_last_price(lastPrice);

    Quotation priceForBuy(870, 0);
    Quotation priceForSell(905, 0);

    StockOperationalData stockOperationalData;
    stockOperationalData.price = 1000;

    stock->operational.detailedData << stockOperationalData;

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*timeUtilsMock, isWeekend(Ge(1704056400000))).WillOnce(Return(false));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());
    EXPECT_CALL(*userStorageMock, readLock());
    EXPECT_CALL(*userStorageMock, getCommission()).WillOnce(Return(0.04f));
    EXPECT_CALL(*userStorageMock, readUnlock());
    EXPECT_CALL(*grpcClientMock, getOrderBook(QThread::currentThread(), QString("aaa-aaa"), 50))
        .WillOnce(Return(getOrderBookResponse));
    EXPECT_CALL(*grpcRetryClientMock, getValidPortfolio(QThread::currentThread(), QString("account-id")))
        .WillOnce(Return(nullptr));

    ASSERT_EQ(thread->trade(), false);

    const std::shared_ptr<tinkoff::PortfolioResponse> portfolioResponse(new tinkoff::PortfolioResponse());

    tinkoff::PortfolioPosition* position1 = portfolioResponse->add_positions(); // portfolioResponse will take ownership
    tinkoff::PortfolioPosition* position2 = portfolioResponse->add_positions(); // portfolioResponse will take ownership

    tinkoff::Quotation*  tinkoffQuantity1     = new tinkoff::Quotation();  // position1 will take ownership
    tinkoff::MoneyValue* tinkoffCurrentPrice1 = new tinkoff::MoneyValue(); // position1 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceFifo1 = new tinkoff::MoneyValue(); // position1 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceWavg1 = new tinkoff::MoneyValue(); // position1 will take ownership
    tinkoff::MoneyValue* tinkoffDailyYield1   = new tinkoff::MoneyValue(); // position1 will take ownership

    tinkoffQuantity1->set_units(100000);
    tinkoffQuantity1->set_nano(0);

    tinkoffCurrentPrice1->set_currency("rub");
    tinkoffCurrentPrice1->set_units(1);
    tinkoffCurrentPrice1->set_nano(0);

    tinkoffAvgPriceFifo1->set_currency("rub");
    tinkoffAvgPriceFifo1->set_units(1);
    tinkoffAvgPriceFifo1->set_nano(0);

    tinkoffAvgPriceWavg1->set_currency("rub");
    tinkoffAvgPriceWavg1->set_units(1);
    tinkoffAvgPriceWavg1->set_nano(0);

    tinkoffDailyYield1->set_currency("rub");
    tinkoffDailyYield1->set_units(0);
    tinkoffDailyYield1->set_nano(0);

    position1->set_instrument_uid(RUBLE_UID);
    position1->set_instrument_type("currency");
    position1->set_allocated_quantity(tinkoffQuantity1);
    position1->set_allocated_current_price(tinkoffCurrentPrice1);
    position1->set_allocated_average_position_price_fifo(tinkoffAvgPriceFifo1);
    position1->set_allocated_average_position_price(tinkoffAvgPriceWavg1);
    position1->set_allocated_daily_yield(tinkoffDailyYield1);

    tinkoff::Quotation*  tinkoffQuantity2     = new tinkoff::Quotation();  // position2 will take ownership
    tinkoff::MoneyValue* tinkoffCurrentPrice2 = new tinkoff::MoneyValue(); // position2 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceFifo2 = new tinkoff::MoneyValue(); // position2 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceWavg2 = new tinkoff::MoneyValue(); // position2 will take ownership
    tinkoff::MoneyValue* tinkoffDailyYield2   = new tinkoff::MoneyValue(); // position2 will take ownership

    tinkoffQuantity2->set_units(4);
    tinkoffQuantity2->set_nano(0);

    tinkoffCurrentPrice2->set_currency("rub");
    tinkoffCurrentPrice2->set_units(870);
    tinkoffCurrentPrice2->set_nano(0);

    tinkoffAvgPriceFifo2->set_currency("rub");
    tinkoffAvgPriceFifo2->set_units(900);
    tinkoffAvgPriceFifo2->set_nano(0);

    tinkoffAvgPriceWavg2->set_currency("rub");
    tinkoffAvgPriceWavg2->set_units(900);
    tinkoffAvgPriceWavg2->set_nano(0);

    tinkoffDailyYield2->set_currency("rub");
    tinkoffDailyYield2->set_units(0);
    tinkoffDailyYield2->set_nano(0);

    position2->set_instrument_uid("aaa-aaa");
    position2->set_instrument_type("etf");
    position2->set_allocated_quantity(tinkoffQuantity2);
    position2->set_allocated_current_price(tinkoffCurrentPrice2);
    position2->set_allocated_average_position_price_fifo(tinkoffAvgPriceFifo2);
    position2->set_allocated_average_position_price(tinkoffAvgPriceWavg2);
    position2->set_allocated_daily_yield(tinkoffDailyYield2);

    const std::shared_ptr<tinkoff::GetMaxLotsResponse> getMaxLotsResponse(new tinkoff::GetMaxLotsResponse());

    tinkoff::GetMaxLotsResponse_BuyLimitsView* buyLimits =
        new tinkoff::GetMaxLotsResponse_BuyLimitsView(); // getMaxLotsResponse will take ownership
    tinkoff::GetMaxLotsResponse_BuyLimitsView* buyMarginLimits =
        new tinkoff::GetMaxLotsResponse_BuyLimitsView(); // getMaxLotsResponse will take ownership

    buyLimits->set_buy_max_lots(5);
    buyMarginLimits->set_buy_max_lots(5);

    getMaxLotsResponse->set_allocated_buy_limits(buyLimits);
    getMaxLotsResponse->set_allocated_buy_margin_limits(buyMarginLimits);

    tinkoff::GetMaxLotsResponse_SellLimitsView* sellLimits =
        new tinkoff::GetMaxLotsResponse_SellLimitsView(); // getMaxLotsResponse will take ownership

    sellLimits->set_sell_max_lots(5);

    getMaxLotsResponse->set_allocated_sell_limits(sellLimits);

    const std::shared_ptr<tinkoff::PostOrderResponse> postOrderResponse(new tinkoff::PostOrderResponse());

    postOrderResponse->set_order_id("order-id");
    postOrderResponse->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    const std::shared_ptr<tinkoff::OrderState> orderState(new tinkoff::OrderState());

    tinkoff::MoneyValue* orderPrice = new tinkoff::MoneyValue(); // orderState will take ownership

    orderPrice->set_units(9999);
    orderPrice->set_nano(0);

    orderState->set_direction(tinkoff::ORDER_DIRECTION_BUY);
    orderState->set_lots_executed(0);
    orderState->set_lots_requested(5);
    orderState->set_allocated_initial_security_price(orderPrice);
    orderState->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    const std::shared_ptr<tinkoff::CancelOrderResponse> cancelOrderResponse(new tinkoff::CancelOrderResponse());

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*timeUtilsMock, isWeekend(Ge(1704056400000))).WillOnce(Return(false));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());
    EXPECT_CALL(*userStorageMock, readLock());
    EXPECT_CALL(*userStorageMock, getCommission()).WillOnce(Return(0.04f));
    EXPECT_CALL(*userStorageMock, readUnlock());
    EXPECT_CALL(*grpcClientMock, getOrderBook(QThread::currentThread(), QString("aaa-aaa"), 50))
        .WillOnce(Return(getOrderBookResponse));
    EXPECT_CALL(*grpcRetryClientMock, getValidPortfolio(QThread::currentThread(), QString("account-id")))
        .WillOnce(Return(portfolioResponse));
    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));
    EXPECT_CALL(*configMock, isHugeBidLimitStockPurchase()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getHugeBidLimitStockPurchasePart()).WillOnce(Return(2.0f));
    EXPECT_CALL(*configMock, isHugeBidLimitByTurnover()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getHugeBidLimitByTurnoverPercent()).WillOnce(Return(1.0f));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(
        *tradeUtilsMock,
        calculateAmountOfLotsToBuy(
            true,
            DoubleEq(2.0f),
            true,
            DoubleEq(1.0f),
            true,
            DoubleEq(103600.0),
            DoubleEq(103600.0),
            1000000,
            DoubleEq(870),
            DoubleEq(870)
        )
    )
        .WillOnce(Return(20));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), priceForBuy))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_BUY,
            5,
            priceForBuy,
            true,
            GRPC_PRIOIRITY_MINOR
        )
    )
        .WillOnce(Return(postOrderResponse));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), priceForSell))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_SELL,
            5,
            priceForSell,
            false,
            GRPC_PRIOIRITY_CRITICAL
        )
    )
        .WillOnce(Return(postOrderResponse));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(30000, QThread::currentThread())).WillOnce(Return(false));
    EXPECT_CALL(*grpcClientMock, getOrderBook(QThread::currentThread(), QString("aaa-aaa"), 50))
        .WillOnce(Return(getOrderBookResponse));
    EXPECT_CALL(*grpcClientMock, getOrderState(QThread::currentThread(), QString("account-id"), QString("order-id")))
        .WillOnce(Return(orderState));
    EXPECT_CALL(*grpcClientMock, getOrderState(QThread::currentThread(), QString("account-id"), QString("order-id")))
        .WillOnce(Return(orderState));
    EXPECT_CALL(*grpcRetryClientMock, getValidPortfolio(QThread::currentThread(), QString("account-id")))
        .WillOnce(Return(portfolioResponse));
    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));
    EXPECT_CALL(*configMock, isHugeBidLimitStockPurchase()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getHugeBidLimitStockPurchasePart()).WillOnce(Return(2.0f));
    EXPECT_CALL(*configMock, isHugeBidLimitByTurnover()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getHugeBidLimitByTurnoverPercent()).WillOnce(Return(1.0f));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(
        *tradeUtilsMock,
        calculateAmountOfLotsToBuy(
            true,
            DoubleEq(2.0f),
            true,
            DoubleEq(1.0f),
            true,
            DoubleEq(103600.0),
            DoubleEq(103600.0),
            1000000,
            DoubleEq(870),
            DoubleEq(870)
        )
    )
        .WillOnce(Return(20));
    EXPECT_CALL(*grpcClientMock, cancelOrder(QThread::currentThread(), QString("account-id"), QString("order-id")))
        .WillOnce(Return(cancelOrderResponse));
    EXPECT_CALL(*grpcClientMock, cancelOrder(QThread::currentThread(), QString("account-id"), QString("order-id")))
        .WillOnce(Return(cancelOrderResponse));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(3000, QThread::currentThread())).WillOnce(Return(true));

    ASSERT_EQ(thread->trade(), false);

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*timeUtilsMock, isWeekend(Ge(1704056400000))).WillOnce(Return(false));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());
    EXPECT_CALL(*userStorageMock, readLock());
    EXPECT_CALL(*userStorageMock, getCommission()).WillOnce(Return(0.04f));
    EXPECT_CALL(*userStorageMock, readUnlock());
    EXPECT_CALL(*grpcClientMock, getOrderBook(QThread::currentThread(), QString("aaa-aaa"), 50))
        .WillOnce(Return(getOrderBookResponse));
    EXPECT_CALL(*grpcRetryClientMock, getValidPortfolio(QThread::currentThread(), QString("account-id")))
        .WillOnce(Return(portfolioResponse));
    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));
    EXPECT_CALL(*configMock, isHugeBidLimitStockPurchase()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getHugeBidLimitStockPurchasePart()).WillOnce(Return(2.0f));
    EXPECT_CALL(*configMock, isHugeBidLimitByTurnover()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getHugeBidLimitByTurnoverPercent()).WillOnce(Return(1.0f));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(
        *tradeUtilsMock,
        calculateAmountOfLotsToBuy(
            true,
            DoubleEq(2.0f),
            true,
            DoubleEq(1.0f),
            true,
            DoubleEq(103600.0),
            DoubleEq(103600.0),
            1000000,
            DoubleEq(870),
            DoubleEq(870)
        )
    )
        .WillOnce(Return(20));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), priceForBuy))
        .WillOnce(Return(nullptr));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), priceForSell))
        .WillOnce(Return(nullptr));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(30000, QThread::currentThread())).WillOnce(Return(true));

    ASSERT_EQ(thread->trade(), false);
}

TEST_F(Test_BiDirTradingThread, Test_checkIfNeedToCancelAndCreateOrder)
{
    const std::shared_ptr<tinkoff::OrderState> orderState(new tinkoff::OrderState());

    tinkoff::MoneyValue* orderPrice = new tinkoff::MoneyValue(); // orderState will take ownership

    orderPrice->set_units(870);
    orderPrice->set_nano(0);

    orderState->set_direction(tinkoff::ORDER_DIRECTION_BUY);
    orderState->set_lots_executed(0);
    orderState->set_lots_requested(5);
    orderState->set_allocated_initial_security_price(orderPrice);
    orderState->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    Quotation price(870, 0);

    bool needToCancel = false;
    bool needToOrder  = false;

    thread->checkIfNeedToCancelAndCreateOrder(orderState, 5, price, needToCancel, needToOrder);

    // clang-format off
    ASSERT_EQ(needToCancel, false);
    ASSERT_EQ(needToOrder,  false);
    // clang-format on

    thread->checkIfNeedToCancelAndCreateOrder(orderState, 10, price, needToCancel, needToOrder);

    // clang-format off
    ASSERT_EQ(needToCancel, true);
    ASSERT_EQ(needToOrder,  true);
    // clang-format on

    thread->checkIfNeedToCancelAndCreateOrder(nullptr, 5, price, needToCancel, needToOrder);

    // clang-format off
    ASSERT_EQ(needToCancel, false);
    ASSERT_EQ(needToOrder,  true);
    // clang-format on
}

TEST_F(Test_BiDirTradingThread, Test_buyWithPrice)
{
    const InSequence seq;

    const std::shared_ptr<tinkoff::GetMaxLotsResponse> getMaxLotsResponse(new tinkoff::GetMaxLotsResponse());

    tinkoff::GetMaxLotsResponse_BuyLimitsView* buyLimits =
        new tinkoff::GetMaxLotsResponse_BuyLimitsView(); // getMaxLotsResponse will take ownership
    tinkoff::GetMaxLotsResponse_BuyLimitsView* buyMarginLimits =
        new tinkoff::GetMaxLotsResponse_BuyLimitsView(); // getMaxLotsResponse will take ownership

    buyLimits->set_buy_max_lots(0);
    buyMarginLimits->set_buy_max_lots(0);

    getMaxLotsResponse->set_allocated_buy_limits(buyLimits);
    getMaxLotsResponse->set_allocated_buy_margin_limits(buyMarginLimits);

    const std::shared_ptr<tinkoff::PostOrderResponse> postOrderResponse(new tinkoff::PostOrderResponse());

    postOrderResponse->set_order_id("order-id");
    postOrderResponse->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    const std::shared_ptr<tinkoff::CancelOrderResponse> cancelOrderResponse(new tinkoff::CancelOrderResponse());

    Quotation price(870, 0);

    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(nullptr));

    thread->buyWithPrice(5, price);

    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));

    thread->buyWithPrice(5, price);

    buyLimits->set_buy_max_lots(5);

    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_BUY,
            5,
            price,
            true,
            GRPC_PRIOIRITY_MINOR
        )
    )
        .WillOnce(Return(nullptr));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(false));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_BUY,
            5,
            price,
            true,
            GRPC_PRIOIRITY_MINOR
        )
    )
        .WillOnce(Return(nullptr));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(true));

    thread->buyWithPrice(5, price);

    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_BUY,
            5,
            price,
            true,
            GRPC_PRIOIRITY_MINOR
        )
    )
        .WillOnce(Return(postOrderResponse));

    thread->buyWithPrice(5, price);

    postOrderResponse->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_REJECTED);

    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_BUY,
            5,
            price,
            true,
            GRPC_PRIOIRITY_MINOR
        )
    )
        .WillOnce(Return(postOrderResponse));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(false));
    EXPECT_CALL(*configMock, isTradeWithMarginCall()).WillOnce(Return(true));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_BUY,
            5,
            price,
            true,
            GRPC_PRIOIRITY_MINOR
        )
    )
        .WillOnce(Return(postOrderResponse));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(true));

    thread->buyWithPrice(5, price);

    EXPECT_CALL(*grpcClientMock, cancelOrder(QThread::currentThread(), QString("account-id"), QString("order-id")))
        .WillOnce(Return(cancelOrderResponse));
}

TEST_F(Test_BiDirTradingThread, Test_sellWithPrice)
{
    const InSequence seq;

    const std::shared_ptr<tinkoff::GetMaxLotsResponse> getMaxLotsResponse(new tinkoff::GetMaxLotsResponse());

    tinkoff::GetMaxLotsResponse_SellLimitsView* sellLimits =
        new tinkoff::GetMaxLotsResponse_SellLimitsView(); // getMaxLotsResponse will take ownership

    sellLimits->set_sell_max_lots(0);

    getMaxLotsResponse->set_allocated_sell_limits(sellLimits);

    const std::shared_ptr<tinkoff::PostOrderResponse> postOrderResponse(new tinkoff::PostOrderResponse());

    postOrderResponse->set_order_id("order-id");
    postOrderResponse->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    const std::shared_ptr<tinkoff::CancelOrderResponse> cancelOrderResponse(new tinkoff::CancelOrderResponse());

    Quotation price(870, 0);

    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(nullptr));

    thread->sellWithPrice(price);

    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));

    thread->sellWithPrice(price);

    sellLimits->set_sell_max_lots(5);

    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_SELL,
            5,
            price,
            false,
            GRPC_PRIOIRITY_CRITICAL
        )
    )
        .WillOnce(Return(nullptr));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(false));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_SELL,
            5,
            price,
            false,
            GRPC_PRIOIRITY_CRITICAL
        )
    )
        .WillOnce(Return(nullptr));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(true));

    thread->sellWithPrice(price);

    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_SELL,
            5,
            price,
            false,
            GRPC_PRIOIRITY_CRITICAL
        )
    )
        .WillOnce(Return(postOrderResponse));

    thread->sellWithPrice(price);

    postOrderResponse->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_REJECTED);

    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_SELL,
            5,
            price,
            false,
            GRPC_PRIOIRITY_CRITICAL
        )
    )
        .WillOnce(Return(postOrderResponse));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(false));
    EXPECT_CALL(*grpcClientMock, getMaxLots(QThread::currentThread(), QString("account-id"), QString("aaa-aaa"), price))
        .WillOnce(Return(getMaxLotsResponse));
    EXPECT_CALL(
        *grpcClientMock,
        postOrder(
            QThread::currentThread(),
            QString("account-id"),
            QString("aaa-aaa"),
            tinkoff::ORDER_DIRECTION_SELL,
            5,
            price,
            false,
            GRPC_PRIOIRITY_CRITICAL
        )
    )
        .WillOnce(Return(postOrderResponse));
    EXPECT_CALL(*timeUtilsMock, interruptibleSleep(1000, QThread::currentThread())).WillOnce(Return(true));

    thread->sellWithPrice(price);

    EXPECT_CALL(*grpcClientMock, cancelOrder(QThread::currentThread(), QString("account-id"), QString("order-id")))
        .WillOnce(Return(cancelOrderResponse));
}

TEST_F(Test_BiDirTradingThread, Test_removeOwnOrdersFromOrderBook)
{
    tinkoff::GetOrderBookResponse getOrderBookResponse;

    tinkoff::Order* bid1 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* bid2 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask1 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask2 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership

    tinkoff::Quotation* bidPrice1 = new tinkoff::Quotation(); // bid will take ownership
    tinkoff::Quotation* bidPrice2 = new tinkoff::Quotation(); // bid will take ownership
    tinkoff::Quotation* askPrice1 = new tinkoff::Quotation(); // ask will take ownership
    tinkoff::Quotation* askPrice2 = new tinkoff::Quotation(); // ask will take ownership
    tinkoff::Quotation* lastPrice = new tinkoff::Quotation(); // getOrderBookResponse will take ownership

    bidPrice1->set_units(870);
    bidPrice1->set_nano(0);
    bidPrice2->set_units(875);
    bidPrice2->set_nano(0);
    askPrice1->set_units(885);
    askPrice1->set_nano(0);
    askPrice2->set_units(890);
    askPrice2->set_nano(0);
    lastPrice->set_units(890);
    lastPrice->set_nano(0);

    bid1->set_quantity(100);
    bid1->set_allocated_price(bidPrice1);
    bid2->set_quantity(200);
    bid2->set_allocated_price(bidPrice2);
    ask1->set_quantity(300);
    ask1->set_allocated_price(askPrice1);
    ask2->set_quantity(400);
    ask2->set_allocated_price(askPrice2);

    getOrderBookResponse.set_allocated_last_price(lastPrice);

    const std::shared_ptr<tinkoff::OrderState> buyOrderState(new tinkoff::OrderState());
    const std::shared_ptr<tinkoff::OrderState> sellOrderState(new tinkoff::OrderState());

    tinkoff::MoneyValue* buyOrderPrice  = new tinkoff::MoneyValue(); // buyOrderState will take ownership
    tinkoff::MoneyValue* sellOrderPrice = new tinkoff::MoneyValue(); // sellOrderState will take ownership

    buyOrderPrice->set_units(875);
    buyOrderPrice->set_nano(0);
    sellOrderPrice->set_units(890);
    sellOrderPrice->set_nano(0);

    buyOrderState->set_direction(tinkoff::ORDER_DIRECTION_BUY);
    buyOrderState->set_lots_executed(0);
    buyOrderState->set_lots_requested(15);
    buyOrderState->set_allocated_initial_security_price(buyOrderPrice);
    buyOrderState->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    sellOrderState->set_direction(tinkoff::ORDER_DIRECTION_SELL);
    sellOrderState->set_lots_executed(0);
    sellOrderState->set_lots_requested(5);
    sellOrderState->set_allocated_initial_security_price(sellOrderPrice);
    sellOrderState->set_execution_report_status(tinkoff::EXECUTION_REPORT_STATUS_NEW);

    // clang-format off
    ASSERT_EQ(getOrderBookResponse.bids_size(),             2);
    ASSERT_EQ(getOrderBookResponse.bids(0).quantity(),      100);
    ASSERT_EQ(getOrderBookResponse.bids(0).price().units(), 870);
    ASSERT_EQ(getOrderBookResponse.bids(0).price().nano(),  0);
    ASSERT_EQ(getOrderBookResponse.bids(1).quantity(),      200);
    ASSERT_EQ(getOrderBookResponse.bids(1).price().units(), 875);
    ASSERT_EQ(getOrderBookResponse.bids(1).price().nano(),  0);
    ASSERT_EQ(getOrderBookResponse.asks_size(),             2);
    ASSERT_EQ(getOrderBookResponse.asks(0).quantity(),      300);
    ASSERT_EQ(getOrderBookResponse.asks(0).price().units(), 885);
    ASSERT_EQ(getOrderBookResponse.asks(0).price().nano(),  0);
    ASSERT_EQ(getOrderBookResponse.asks(1).quantity(),      400);
    ASSERT_EQ(getOrderBookResponse.asks(1).price().units(), 890);
    ASSERT_EQ(getOrderBookResponse.asks(1).price().nano(),  0);
    // clang-format on

    thread->removeOwnOrdersFromOrderBook(getOrderBookResponse, buyOrderState, sellOrderState);

    // clang-format off
    ASSERT_EQ(getOrderBookResponse.bids_size(),             2);
    ASSERT_EQ(getOrderBookResponse.bids(0).quantity(),      100);
    ASSERT_EQ(getOrderBookResponse.bids(0).price().units(), 870);
    ASSERT_EQ(getOrderBookResponse.bids(0).price().nano(),  0);
    ASSERT_EQ(getOrderBookResponse.bids(1).quantity(),      185);
    ASSERT_EQ(getOrderBookResponse.bids(1).price().units(), 875);
    ASSERT_EQ(getOrderBookResponse.bids(1).price().nano(),  0);
    ASSERT_EQ(getOrderBookResponse.asks_size(),             2);
    ASSERT_EQ(getOrderBookResponse.asks(0).quantity(),      300);
    ASSERT_EQ(getOrderBookResponse.asks(0).price().units(), 885);
    ASSERT_EQ(getOrderBookResponse.asks(0).price().nano(),  0);
    ASSERT_EQ(getOrderBookResponse.asks(1).quantity(),      395);
    ASSERT_EQ(getOrderBookResponse.asks(1).price().units(), 890);
    ASSERT_EQ(getOrderBookResponse.asks(1).price().nano(),  0);
    // clang-format on
}

TEST_F(Test_BiDirTradingThread, Test_calculateBuySellPriceAndLots)
{
    const InSequence seq;

    Instruments instruments;
    Instrument  instrument;

    instrument.ticker            = "ABBA";
    instrument.name              = "Abstract Basics";
    instrument.lot               = 1;
    instrument.nominal           = 1.0;
    instrument.pricePrecision    = 2;
    instrument.minPriceIncrement = Quotation(1, 0);

    instruments["aaa-aaa"] = instrument;

    BiDirInfos biDirInfos;
    BiDirInfo  biDirInfo;

    biDirInfo.spread     = 0.5f;
    biDirInfo.maxSpread  = 5.0f;
    biDirInfo.minYield   = 0.1f;
    biDirInfo.totalYield = 10.0f;
    biDirInfo.priority   = BIDIR_PRIORITY_LOW;

    biDirInfos["aaa-aaa"] = biDirInfo;

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*timeUtilsMock, isWeekend(Ge(1704056400000))).WillOnce(Return(false));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());

    thread->getInstrumentData();

    tinkoff::GetOrderBookResponse tinkoffOrderBook;

    tinkoff::Order* bid = tinkoffOrderBook.add_bids(); // tinkoffOrderBook will take ownership
    tinkoff::Order* ask = tinkoffOrderBook.add_asks(); // tinkoffOrderBook will take ownership

    tinkoff::Quotation* bidPrice  = new tinkoff::Quotation(); // bid will take ownership
    tinkoff::Quotation* askPrice  = new tinkoff::Quotation(); // ask will take ownership
    tinkoff::Quotation* lastPrice = new tinkoff::Quotation(); // tinkoffOrderBook will take ownership

    bidPrice->set_units(870);
    bidPrice->set_nano(0);
    askPrice->set_units(905);
    askPrice->set_nano(0);
    lastPrice->set_units(905);
    lastPrice->set_nano(0);

    bid->set_quantity(100);
    bid->set_allocated_price(bidPrice);
    ask->set_quantity(100);
    ask->set_allocated_price(askPrice);

    tinkoffOrderBook.set_allocated_last_price(lastPrice);

    tinkoff::PortfolioResponse tinkoffPortfolio;

    tinkoff::PortfolioPosition* position1 = tinkoffPortfolio.add_positions(); // tinkoffPortfolio will take ownership
    tinkoff::PortfolioPosition* position2 = tinkoffPortfolio.add_positions(); // tinkoffPortfolio will take ownership

    tinkoff::Quotation*  tinkoffQuantity1     = new tinkoff::Quotation();  // position1 will take ownership
    tinkoff::MoneyValue* tinkoffCurrentPrice1 = new tinkoff::MoneyValue(); // position1 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceFifo1 = new tinkoff::MoneyValue(); // position1 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceWavg1 = new tinkoff::MoneyValue(); // position1 will take ownership
    tinkoff::MoneyValue* tinkoffDailyYield1   = new tinkoff::MoneyValue(); // position1 will take ownership

    tinkoffQuantity1->set_units(100000);
    tinkoffQuantity1->set_nano(0);

    tinkoffCurrentPrice1->set_currency("rub");
    tinkoffCurrentPrice1->set_units(1);
    tinkoffCurrentPrice1->set_nano(0);

    tinkoffAvgPriceFifo1->set_currency("rub");
    tinkoffAvgPriceFifo1->set_units(1);
    tinkoffAvgPriceFifo1->set_nano(0);

    tinkoffAvgPriceWavg1->set_currency("rub");
    tinkoffAvgPriceWavg1->set_units(1);
    tinkoffAvgPriceWavg1->set_nano(0);

    tinkoffDailyYield1->set_currency("rub");
    tinkoffDailyYield1->set_units(0);
    tinkoffDailyYield1->set_nano(0);

    position1->set_instrument_uid(RUBLE_UID);
    position1->set_instrument_type("currency");
    position1->set_allocated_quantity(tinkoffQuantity1);
    position1->set_allocated_current_price(tinkoffCurrentPrice1);
    position1->set_allocated_average_position_price_fifo(tinkoffAvgPriceFifo1);
    position1->set_allocated_average_position_price(tinkoffAvgPriceWavg1);
    position1->set_allocated_daily_yield(tinkoffDailyYield1);

    tinkoff::Quotation*  tinkoffQuantity2     = new tinkoff::Quotation();  // position2 will take ownership
    tinkoff::MoneyValue* tinkoffCurrentPrice2 = new tinkoff::MoneyValue(); // position2 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceFifo2 = new tinkoff::MoneyValue(); // position2 will take ownership
    tinkoff::MoneyValue* tinkoffAvgPriceWavg2 = new tinkoff::MoneyValue(); // position2 will take ownership
    tinkoff::MoneyValue* tinkoffDailyYield2   = new tinkoff::MoneyValue(); // position2 will take ownership

    tinkoffQuantity2->set_units(-4);
    tinkoffQuantity2->set_nano(0);

    tinkoffCurrentPrice2->set_currency("rub");
    tinkoffCurrentPrice2->set_units(870);
    tinkoffCurrentPrice2->set_nano(0);

    tinkoffAvgPriceFifo2->set_currency("rub");
    tinkoffAvgPriceFifo2->set_units(900);
    tinkoffAvgPriceFifo2->set_nano(0);

    tinkoffAvgPriceWavg2->set_currency("rub");
    tinkoffAvgPriceWavg2->set_units(900);
    tinkoffAvgPriceWavg2->set_nano(0);

    tinkoffDailyYield2->set_currency("rub");
    tinkoffDailyYield2->set_units(0);
    tinkoffDailyYield2->set_nano(0);

    position2->set_instrument_uid("aaa-aaa");
    position2->set_instrument_type("etf");
    position2->set_allocated_quantity(tinkoffQuantity2);
    position2->set_allocated_current_price(tinkoffCurrentPrice2);
    position2->set_allocated_average_position_price_fifo(tinkoffAvgPriceFifo2);
    position2->set_allocated_average_position_price(tinkoffAvgPriceWavg2);
    position2->set_allocated_daily_yield(tinkoffDailyYield2);

    qint64    lotsToBuy  = -1;
    qint64    lotsToSell = -1;
    Quotation buyPrice;
    Quotation sellPrice;

    thread->calculateBuySellPriceAndLots(tinkoffOrderBook, tinkoffPortfolio, 0.04f, lotsToBuy, lotsToSell, buyPrice, sellPrice);

    // clang-format off
    ASSERT_EQ(lotsToBuy,  -1);
    ASSERT_EQ(lotsToSell, -1);
    ASSERT_EQ(buyPrice,   Quotation());
    ASSERT_EQ(sellPrice,  Quotation());
    // clang-format on

    tinkoffQuantity2->set_units(4);

    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));

    thread->calculateBuySellPriceAndLots(tinkoffOrderBook, tinkoffPortfolio, 0.04f, lotsToBuy, lotsToSell, buyPrice, sellPrice);

    // clang-format off
    ASSERT_EQ(lotsToBuy,  0);
    ASSERT_EQ(lotsToSell, 4);
    ASSERT_EQ(buyPrice,   Quotation(870, 0));
    ASSERT_EQ(sellPrice,  Quotation(905, 0));
    // clang-format on
}

TEST_F(Test_BiDirTradingThread, Test_calculateBuyPrice)
{
    const InSequence seq;

    Instruments instruments;
    Instrument  instrument;

    instrument.ticker            = "ABBA";
    instrument.name              = "Abstract Basics";
    instrument.lot               = 1;
    instrument.nominal           = 1.0;
    instrument.pricePrecision    = 2;
    instrument.minPriceIncrement = Quotation(1, 0);

    instruments["aaa-aaa"] = instrument;

    BiDirInfos biDirInfos;

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());

    thread->getInstrumentData();

    tinkoff::GetOrderBookResponse getOrderBookResponse;

    tinkoff::Order* bid1 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* bid2 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* bid3 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* bid4 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask1 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask2 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership

    tinkoff::Quotation* bidPrice1 = new tinkoff::Quotation(); // bid1 will take ownership
    tinkoff::Quotation* bidPrice2 = new tinkoff::Quotation(); // bid2 will take ownership
    tinkoff::Quotation* bidPrice3 = new tinkoff::Quotation(); // bid3 will take ownership
    tinkoff::Quotation* bidPrice4 = new tinkoff::Quotation(); // bid4 will take ownership
    tinkoff::Quotation* askPrice1 = new tinkoff::Quotation(); // ask1 will take ownership
    tinkoff::Quotation* askPrice2 = new tinkoff::Quotation(); // ask2 will take ownership
    tinkoff::Quotation* lastPrice = new tinkoff::Quotation(); // getOrderBookResponse will take ownership

    bidPrice1->set_units(895);
    bidPrice1->set_nano(0);
    bidPrice2->set_units(870);
    bidPrice2->set_nano(0);
    bidPrice3->set_units(805);
    bidPrice3->set_nano(0);
    bidPrice4->set_units(800);
    bidPrice4->set_nano(0);
    askPrice1->set_units(900);
    askPrice1->set_nano(0);
    askPrice2->set_units(905);
    askPrice2->set_nano(0);
    lastPrice->set_units(905);
    lastPrice->set_nano(0);

    bid1->set_quantity(100);
    bid1->set_allocated_price(bidPrice1);
    bid2->set_quantity(200);
    bid2->set_allocated_price(bidPrice2);
    bid3->set_quantity(50);
    bid3->set_allocated_price(bidPrice3);
    bid4->set_quantity(70);
    bid4->set_allocated_price(bidPrice4);
    ask1->set_quantity(300);
    ask1->set_allocated_price(askPrice1);
    ask2->set_quantity(400);
    ask2->set_allocated_price(askPrice2);

    getOrderBookResponse.set_allocated_last_price(lastPrice);

    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));

    ASSERT_EQ(thread->calculateBuyPrice(getOrderBookResponse, BIDIR_MODE_HUGE_BID), Quotation(870, 0));

    EXPECT_CALL(*configMock, getHugeSpread()).WillOnce(Return(0.7f));
    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));

    ASSERT_EQ(thread->calculateBuyPrice(getOrderBookResponse, BIDIR_MODE_HUGE_SPREAD), Quotation(870, 0));

    fillWithData({
        100.0f,
        100.0f,
        100.0f,
        100.0f,
        100.0f,
        100.0f,
        100.0f,
        100.0f,
        900.0f,
        900.0f,
        900.0f,
        900.0f,
        900.0f,
        900.0f,
        900.0f,
    });

    thread->testSetStepForTripleCheck(3);

    EXPECT_CALL(*configMock, isAdditionalGap()).WillOnce(Return(true));
    EXPECT_CALL(*configMock, getAdditionalGapPercent()).WillOnce(Return(0.1f));

    ASSERT_EQ(thread->calculateBuyPrice(getOrderBookResponse, BIDIR_MODE_HUGE_BID), Quotation(805, 0));
}

TEST_F(Test_BiDirTradingThread, Test_calculateSellPrice)
{
    const InSequence seq;

    Instruments instruments;
    Instrument  instrument;

    instrument.ticker            = "ABBA";
    instrument.name              = "Abstract Basics";
    instrument.lot               = 1;
    instrument.nominal           = 1.0;
    instrument.pricePrecision    = 2;
    instrument.minPriceIncrement = Quotation(1, 0);

    instruments["aaa-aaa"] = instrument;

    BiDirInfos biDirInfos;

    EXPECT_CALL(*instrumentsStorageMock, readLock());
    EXPECT_CALL(*instrumentsStorageMock, getInstruments()).WillOnce(ReturnRef(instruments));
    EXPECT_CALL(*instrumentsStorageMock, readUnlock());
    EXPECT_CALL(*biDirInfosStorageMock, readLock());
    EXPECT_CALL(*biDirInfosStorageMock, getBiDirInfos()).WillOnce(ReturnRef(biDirInfos));
    EXPECT_CALL(*biDirInfosStorageMock, readUnlock());

    thread->getInstrumentData();

    tinkoff::GetOrderBookResponse getOrderBookResponse;

    tinkoff::Order* bid1 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* bid2 = getOrderBookResponse.add_bids(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask1 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask2 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask3 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership
    tinkoff::Order* ask4 = getOrderBookResponse.add_asks(); // getOrderBookResponse will take ownership

    tinkoff::Quotation* bidPrice1 = new tinkoff::Quotation(); // bid1 will take ownership
    tinkoff::Quotation* bidPrice2 = new tinkoff::Quotation(); // bid2 will take ownership
    tinkoff::Quotation* askPrice1 = new tinkoff::Quotation(); // ask1 will take ownership
    tinkoff::Quotation* askPrice2 = new tinkoff::Quotation(); // ask2 will take ownership
    tinkoff::Quotation* askPrice3 = new tinkoff::Quotation(); // ask3 will take ownership
    tinkoff::Quotation* askPrice4 = new tinkoff::Quotation(); // ask4 will take ownership
    tinkoff::Quotation* lastPrice = new tinkoff::Quotation(); // getOrderBookResponse will take ownership

    bidPrice1->set_units(860);
    bidPrice1->set_nano(0);
    bidPrice2->set_units(855);
    bidPrice2->set_nano(0);
    askPrice1->set_units(900);
    askPrice1->set_nano(0);
    askPrice2->set_units(901);
    askPrice2->set_nano(0);
    askPrice3->set_units(904);
    askPrice3->set_nano(0);
    askPrice4->set_units(905);
    askPrice4->set_nano(0);
    lastPrice->set_units(907);
    lastPrice->set_nano(0);

    bid1->set_quantity(100);
    bid1->set_allocated_price(bidPrice1);
    bid2->set_quantity(200);
    bid2->set_allocated_price(bidPrice2);
    ask1->set_quantity(300);
    ask1->set_allocated_price(askPrice1);
    ask2->set_quantity(400);
    ask2->set_allocated_price(askPrice2);
    ask3->set_quantity(500);
    ask3->set_allocated_price(askPrice3);
    ask4->set_quantity(600);
    ask4->set_allocated_price(askPrice4);

    getOrderBookResponse.set_allocated_last_price(lastPrice);

    ASSERT_EQ(thread->calculateSellPrice(getOrderBookResponse, 870.0, 0.04f), Quotation(900, 0));

    ASSERT_EQ(thread->calculateSellPrice(getOrderBookResponse, 899.0, 0.04f), Quotation(904, 0));
}
