#include "src/widgets/tablemodels/portfoliotreemodel/portfoliotreemodel.h"

#include <QBrush>
#include <QDebug>
#include <algorithm>
#include <execution>

#include "src/threads/parallelhelper/parallelhelperthread.h"
#include "src/widgets/tablemodels/modelroles.h"
#include "src/widgets/tablemodels/portfoliotreemodel/comparators.h"



constexpr float ZERO_LIMIT      = 0.0001f;
constexpr float HUNDRED_PERCENT = 100.0f;

const QBrush GREEN_COLOR               = QBrush(QColor("#2BD793")); // clazy:exclude=non-pod-global-static
const QBrush RED_COLOR                 = QBrush(QColor("#ED6F7E")); // clazy:exclude=non-pod-global-static
const QBrush NORMAL_COLOR              = QBrush(QColor("#97AEC4")); // clazy:exclude=non-pod-global-static
const QColor CATEGORY_BACKGROUND_COLOR = QColor("#354450");         // clazy:exclude=non-pod-global-static
const QColor CATEGORY_FONT_COLOR       = QColor("#BFBFBF");         // clazy:exclude=non-pod-global-static
const QColor CELL_BACKGROUND_COLOR     = QColor("#2C3C4B");         // clazy:exclude=non-pod-global-static
const QColor CELL_FONT_COLOR           = QColor("#97AEC4");         // clazy:exclude=non-pod-global-static



PortfolioTreeModel::PortfolioTreeModel(IInstrumentsStorage* instrumentsStorage, QObject* parent) :
    IPortfolioTreeModel(parent),
    mInstrumentsStorage(instrumentsStorage),
    mHeader(),
    mHelpIcon(":/assets/images/question.png"),
    mPortfolio(),
    mSortColumn(PORTFOLIO_NAME_COLUMN),
    mSortOrder(Qt::AscendingOrder),
    mShowMoney(true),
    mLastPricesUpdates()
{
    qDebug() << "Create PortfolioTreeModel";

    mHeader << tr("Name") << tr("Available") << tr("Price") << tr("Avg price") << tr("Cost") << tr("Part") << tr("Yield")
            << tr("Yield, %") << tr("Daily yield, %");
    Q_ASSERT_X(mHeader.size() == PORTFOLIO_COLUMN_COUNT, __FUNCTION__, "Header is incorrect");

    mBondString = tr("Bond");
}

PortfolioTreeModel::~PortfolioTreeModel()
{
    qDebug() << "Destroy PortfolioTreeModel";
}

QModelIndex PortfolioTreeModel::index(int row, int column, const QModelIndex& parent) const
{
    if (!parent.isValid())
    {
        return createIndex(row, column);
    }

    return createIndex(row, column, &mPortfolio.positions.at(parent.row()));
}

QModelIndex PortfolioTreeModel::parent(const QModelIndex& child) const
{
    const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(child.internalPointer());

    if (category != nullptr)
    {
        return createIndex(category->id, 0);
    }

    return QModelIndex();
}

int PortfolioTreeModel::rowCount(const QModelIndex& parent) const
{
    if (!parent.isValid())
    {
        return mPortfolio.positions.size();
    }

    const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(parent.internalPointer());

    if (category == nullptr)
    {
        return mPortfolio.positions.at(parent.row()).items.size();
    }

    return 0;
}

int PortfolioTreeModel::columnCount(const QModelIndex& /*parent*/) const
{
    return PORTFOLIO_COLUMN_COUNT;
}

QVariant PortfolioTreeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role == Qt::DisplayRole)
    {
        if (orientation == Qt::Horizontal)
        {
            return mHeader.at(section);
        }

        return section + 1;
    }

    if (role == Qt::ToolTipRole)
    {
        if (orientation == Qt::Horizontal)
        {
            if (section == PORTFOLIO_AVG_PRICE_COLUMN)
            {
                return tr("Average price by FIFO");
            }
        }

        return QVariant();
    }

    if (role == Qt::DecorationRole)
    {
        if (orientation == Qt::Horizontal)
        {
            if (section == PORTFOLIO_AVG_PRICE_COLUMN)
            {
                return mHelpIcon;
            }
        }

        return QVariant();
    }

    return QVariant();
}

static QVariant categoryNameDisplayRole(bool /*showMoney*/, const PortfolioCategoryItem& category)
{
    return category.name;
}

static QVariant categoryCostDisplayRole(bool showMoney, const PortfolioCategoryItem& category)
{
    return showMoney ? QString::number(category.cost, 'f', 2) + " \u20BD" : "*** \u20BD";
}

static QVariant categoryPartDisplayRole(bool /*showMoney*/, const PortfolioCategoryItem& category)
{
    return QString::number(category.part, 'f', 2) + "%";
}

static QVariant categoryNothingDisplayRole(bool /*showMoney*/, const PortfolioCategoryItem& /*category*/)
{
    return QVariant();
}

using CategoryDisplayRoleHandler = QVariant (*)(bool showMoney, const PortfolioCategoryItem& category);

static const CategoryDisplayRoleHandler CATEGORY_DISPLAY_ROLE_HANDLER[PORTFOLIO_COLUMN_COUNT]{
    categoryNameDisplayRole,
    categoryNothingDisplayRole,
    categoryNothingDisplayRole,
    categoryNothingDisplayRole,
    categoryCostDisplayRole,
    categoryPartDisplayRole,
    categoryNothingDisplayRole,
    categoryNothingDisplayRole,
    categoryNothingDisplayRole
};

static QVariant itemNameDisplayRole(bool /*showMoney*/, const PortfolioItem& item)
{
    return item.instrumentTicker;
}

static QVariant itemAvailableDisplayRole(bool showMoney, const PortfolioItem& item)
{
    const double value = item.available;

    if (static_cast<qint64>(value) * 1000 == static_cast<qint64>(value * 1000)) // NOLINT(readability-magic-numbers)
    {
        return showMoney || item.showPrices ? QString::number(static_cast<qint64>(value)) : "***";
    }

    return showMoney || item.showPrices ? QString::number(value, 'f', 2) : "***";
}

static QVariant itemPriceDisplayRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    return showMoney ? QString::number(item.price, 'f', item.pricePrecision) + " \u20BD" : "*** \u20BD";
}

static QVariant itemAvgPriceDisplayRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    return showMoney ? QString::number(item.avgPriceFifo, 'f', item.pricePrecision) + " \u20BD" : "*** \u20BD";
}

static QVariant itemCostDisplayRole(bool showMoney, const PortfolioItem& item)
{
    return showMoney ? QString::number(item.cost, 'f', 2) + " \u20BD" : "*** \u20BD";
}

static QVariant itemPartDisplayRole(bool /*showMoney*/, const PortfolioItem& item)
{
    return QString::number(item.part, 'f', 2) + "%";
}

static QVariant itemYieldDisplayRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    const QString prefix = item.yield > 0 ? "+" : (item.yield < 0 ? "-" : "");

    return prefix + (showMoney ? QString::number(qAbs(item.yield), 'f', 2) + " \u20BD" : "*** \u20BD");
}

static QVariant itemYieldPercentDisplayRole(bool /*showMoney*/, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    const QString prefix = item.yieldPercent > 0 ? "+" : "";

    return prefix + QString::number(item.yieldPercent, 'f', 2) + "%";
}

static QVariant itemDailyYieldDisplayRole(bool /*showMoney*/, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    const QString prefix = item.dailyYieldPercent > 0 ? "+" : "";

    return prefix + QString::number(item.dailyYieldPercent, 'f', 2) + "%";
}

using ItemDisplayRoleHandler = QVariant (*)(bool showMoney, const PortfolioItem& item);

static const ItemDisplayRoleHandler ITEM_DISPLAY_ROLE_HANDLER[PORTFOLIO_COLUMN_COUNT]{
    itemNameDisplayRole,
    itemAvailableDisplayRole,
    itemPriceDisplayRole,
    itemAvgPriceDisplayRole,
    itemCostDisplayRole,
    itemPartDisplayRole,
    itemYieldDisplayRole,
    itemYieldPercentDisplayRole,
    itemDailyYieldDisplayRole
};

static QVariant itemYieldForegroundRole(const PortfolioItem& item)
{
    if (item.yield > -ZERO_LIMIT && item.yield < ZERO_LIMIT)
    {
        return NORMAL_COLOR;
    }

    if (item.yield > 0)
    {
        return GREEN_COLOR;
    }

    return RED_COLOR;
}

static QVariant itemYieldPercentForegroundRole(const PortfolioItem& item)
{
    if (item.yieldPercent > -ZERO_LIMIT && item.yieldPercent < ZERO_LIMIT)
    {
        return NORMAL_COLOR;
    }

    if (item.yieldPercent > 0)
    {
        return GREEN_COLOR;
    }

    return RED_COLOR;
}

static QVariant itemDailyYieldForegroundRole(const PortfolioItem& item)
{
    if (item.dailyYieldPercent > -ZERO_LIMIT && item.dailyYieldPercent < ZERO_LIMIT)
    {
        return NORMAL_COLOR;
    }

    if (item.dailyYieldPercent > 0)
    {
        return GREEN_COLOR;
    }

    return RED_COLOR;
}

static QVariant itemNothingForegroundRole(const PortfolioItem& /*item*/)
{
    return QVariant();
}

using ItemForegroundRoleHandler = QVariant (*)(const PortfolioItem& item);

static const ItemForegroundRoleHandler ITEM_FOREGROUND_ROLE_HANDLER[PORTFOLIO_COLUMN_COUNT]{
    itemNothingForegroundRole,
    itemNothingForegroundRole,
    itemNothingForegroundRole,
    itemNothingForegroundRole,
    itemNothingForegroundRole,
    itemNothingForegroundRole,
    itemYieldForegroundRole,
    itemYieldPercentForegroundRole,
    itemDailyYieldForegroundRole
};

static QVariant itemAvgPriceTooltipRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    return QObject::tr("Average price by WAVG: %1")
        .arg(showMoney ? QString::number(item.avgPriceWavg, 'f', item.pricePrecision) + " \u20BD" : "*** \u20BD");
}

static QVariant itemCostTooltipRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    return QObject::tr("With yield: %1")
        .arg(showMoney ? QString::number(item.cost + item.yield, 'f', 2) + " \u20BD" : "*** \u20BD");
}

static QVariant itemYieldPercentTooltipRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    return QObject::tr("From: %1")
        .arg(
            showMoney ? QString::number(item.available > 0 ? item.avgPriceFifo : item.price, 'f', item.pricePrecision) + " \u20BD"
                      : "*** \u20BD"
        );
}

static QVariant itemDailyYieldTooltipRole(bool showMoney, const PortfolioItem& item)
{
    if (!item.showPrices)
    {
        return QVariant();
    }

    return QObject::tr("From: %1")
        .arg(showMoney ? QString::number(item.priceForDailyYield, 'f', item.pricePrecision) + " \u20BD" : "*** \u20BD");
}

static QVariant itemNothingTooltipRole(bool /*showMoney*/, const PortfolioItem& /*item*/)
{
    return QVariant();
}

using ItemTooltipRoleHandler = QVariant (*)(bool showMoney, const PortfolioItem& item);

static const ItemTooltipRoleHandler ITEM_TOOLTIP_ROLE_HANDLER[PORTFOLIO_COLUMN_COUNT]{
    itemNothingTooltipRole,
    itemNothingTooltipRole,
    itemNothingTooltipRole,
    itemAvgPriceTooltipRole,
    itemCostTooltipRole,
    itemNothingTooltipRole,
    itemNothingTooltipRole,
    itemYieldPercentTooltipRole,
    itemDailyYieldTooltipRole
};

QVariant PortfolioTreeModel::data(const QModelIndex& index, int role) const
{
    if (role == Qt::DisplayRole)
    {
        const int row    = index.row();
        const int column = index.column();

        const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(index.internalPointer());

        if (category == nullptr)
        {
            return CATEGORY_DISPLAY_ROLE_HANDLER[column](mShowMoney, mPortfolio.positions.at(row));
        }

        return ITEM_DISPLAY_ROLE_HANDLER[column](mShowMoney, mPortfolio.positions.at(category->id).items.at(row));
    }

    if (role == Qt::ForegroundRole)
    {
        const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(index.internalPointer());

        if (category == nullptr)
        {
            return QVariant();
        }

        const int row    = index.row();
        const int column = index.column();

        return ITEM_FOREGROUND_ROLE_HANDLER[column](mPortfolio.positions.at(category->id).items.at(row));
    }

    if (role == Qt::ToolTipRole)
    {
        const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(index.internalPointer());

        if (category == nullptr)
        {
            return QVariant();
        }

        const int row    = index.row();
        const int column = index.column();

        return ITEM_TOOLTIP_ROLE_HANDLER[column](mShowMoney, mPortfolio.positions.at(category->id).items.at(row));
    }

    if (role == ROLE_INSTRUMENT_LOGO)
    {
        const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(index.internalPointer());

        if (category == nullptr)
        {
            return QVariant();
        }

        const int row = index.row();
        Q_ASSERT_X(index.column() == PORTFOLIO_NAME_COLUMN, __FUNCTION__, "Unexpected behavior");

        return reinterpret_cast<qint64>(mPortfolio.positions.at(category->id).items.at(row).instrumentLogo);
    }

    if (role == ROLE_INSTRUMENT_NAME)
    {
        const int row = index.row();
        Q_ASSERT_X(index.column() == PORTFOLIO_NAME_COLUMN, __FUNCTION__, "Unexpected behavior");

        const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(index.internalPointer());

        if (category == nullptr)
        {
            return mPortfolio.positions.at(row).name;
        }

        return mPortfolio.positions.at(category->id).items.at(row).instrumentName;
    }

    if (role == ROLE_PORTFOLIO_ITEM)
    {
        const PortfolioCategoryItem* category = reinterpret_cast<PortfolioCategoryItem*>(index.internalPointer());

        if (category == nullptr)
        {
            return QVariant();
        }

        const int row = index.row();

        return reinterpret_cast<qint64>(&mPortfolio.positions.at(category->id).items.at(row));
    }

    return QVariant();
}

void PortfolioTreeModel::sort(int column, Qt::SortOrder order)
{
    if (mSortColumn != column || mSortOrder != order)
    {
        const QList<QPersistentModelIndex> parents;

        emit layoutAboutToBeChanged(parents, QAbstractItemModel::VerticalSortHint);

        if (mSortColumn != column)
        {
            mSortColumn = column;
            mSortOrder  = order;

            for (PortfolioCategoryItem& category : mPortfolio.positions)
            {
                sortCategory(&category.items);
            }
        }
        else
        {
            mSortOrder = order;

            for (PortfolioCategoryItem& category : mPortfolio.positions)
            {
                reverseCategory(&category.items);
            }
        }

        emit layoutChanged(parents, QAbstractItemModel::VerticalSortHint);
    }
}

void PortfolioTreeModel::setShowMoney(bool value)
{
    beginResetModel();
    mShowMoney = value;
    endResetModel();
}

void PortfolioTreeModel::portfolioChanged(const Portfolio& portfolio)
{
    beginResetModel();

    mPortfolio = portfolio;

    for (PortfolioCategoryItem& category : mPortfolio.positions)
    {
        sortCategory(&category.items);
    }

    endResetModel();
}

void PortfolioTreeModel::lastPriceChanged(const QString& instrumentId, float price)
{
    mLastPricesUpdates[instrumentId] = price;
}

bool PortfolioTreeModel::updateLastPrices()
{
    const bool res = !mLastPricesUpdates.isEmpty();

    if (res)
    {
        const bool needToSort = mSortColumn == PORTFOLIO_PRICE_COLUMN || mSortColumn == PORTFOLIO_YIELD_COLUMN ||
                                mSortColumn == PORTFOLIO_YIELD_PERCENT_COLUMN || mSortColumn == PORTFOLIO_DAILY_YIELD_COLUMN;

        for (PortfolioCategoryItem& category : mPortfolio.positions)
        {
            updatePriceInCategory(&category, !needToSort);
        }

        mLastPricesUpdates.clear();

        if (needToSort)
        {
            emit layoutAboutToBeChanged();

            for (PortfolioCategoryItem& category : mPortfolio.positions)
            {
                sortCategory(&category.items);
            }

            emit layoutChanged();
        }
    }

    return res;
}

void PortfolioTreeModel::exportToExcel(QXlsx::Document& doc) const
{
    QXlsx::Format categoryStyle;
    categoryStyle.setFontBold(true);
    categoryStyle.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    categoryStyle.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    categoryStyle.setFillPattern(QXlsx::Format::PatternSolid);
    categoryStyle.setPatternBackgroundColor(CATEGORY_BACKGROUND_COLOR);
    categoryStyle.setFontColor(CATEGORY_FONT_COLOR);

    QXlsx::Format categoryRubleStyle;
    categoryRubleStyle.setFontBold(true);
    categoryRubleStyle.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    categoryRubleStyle.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    categoryRubleStyle.setNumberFormat("0.00 \u20BD");
    categoryRubleStyle.setFillPattern(QXlsx::Format::PatternSolid);
    categoryRubleStyle.setPatternBackgroundColor(CATEGORY_BACKGROUND_COLOR);
    categoryRubleStyle.setFontColor(CATEGORY_FONT_COLOR);

    QXlsx::Format categoryPercentStyle;
    categoryPercentStyle.setFontBold(true);
    categoryPercentStyle.setHorizontalAlignment(QXlsx::Format::AlignHCenter);
    categoryPercentStyle.setVerticalAlignment(QXlsx::Format::AlignVCenter);
    categoryPercentStyle.setNumberFormat("0.00%");
    categoryPercentStyle.setFillPattern(QXlsx::Format::PatternSolid);
    categoryPercentStyle.setPatternBackgroundColor(CATEGORY_BACKGROUND_COLOR);
    categoryPercentStyle.setFontColor(CATEGORY_FONT_COLOR);

    QXlsx::Format cellStyle;
    cellStyle.setFillPattern(QXlsx::Format::PatternSolid);
    cellStyle.setBorderStyle(QXlsx::Format::BorderThin);
    cellStyle.setPatternBackgroundColor(CELL_BACKGROUND_COLOR);
    cellStyle.setFontColor(CELL_FONT_COLOR);

    int curRow = 2;

    for (const PortfolioCategoryItem& category : mPortfolio.positions)
    {
        // clang-format off
        doc.write(curRow, PORTFOLIO_NAME_COLUMN + 1,          category.name, categoryStyle);
        doc.write(curRow, PORTFOLIO_AVAILABLE_COLUMN + 1,     "", categoryStyle);
        doc.write(curRow, PORTFOLIO_PRICE_COLUMN + 1,         "", categoryStyle);
        doc.write(curRow, PORTFOLIO_AVG_PRICE_COLUMN + 1,     "", categoryStyle);
        doc.write(curRow, PORTFOLIO_COST_COLUMN + 1,          category.cost, categoryRubleStyle);
        doc.write(curRow, PORTFOLIO_PART_COLUMN + 1,          category.part / HUNDRED_PERCENT, categoryPercentStyle);
        doc.write(curRow, PORTFOLIO_YIELD_COLUMN + 1,         "", categoryStyle);
        doc.write(curRow, PORTFOLIO_YIELD_PERCENT_COLUMN + 1, "", categoryStyle);
        doc.write(curRow, PORTFOLIO_DAILY_YIELD_COLUMN + 1,   "", categoryStyle);
        // clang-format on

        ++curRow;

        for (const PortfolioItem& item : category.items)
        {
            if (item.showPrices)
            {
                // clang-format off
                doc.write(curRow, PORTFOLIO_NAME_COLUMN + 1,          item.instrumentName,                      cellStyle);
                doc.write(curRow, PORTFOLIO_AVAILABLE_COLUMN + 1,     item.available,                           cellStyle);
                doc.write(curRow, PORTFOLIO_PRICE_COLUMN + 1,         item.price,                               createRubleFormat(CELL_FONT_COLOR, false, item.pricePrecision));
                doc.write(curRow, PORTFOLIO_AVG_PRICE_COLUMN + 1,     item.avgPriceFifo,                        createRubleFormat(CELL_FONT_COLOR, false, item.pricePrecision));
                doc.write(curRow, PORTFOLIO_COST_COLUMN + 1,          item.cost,                                createRubleFormat(CELL_FONT_COLOR, false, 2));
                doc.write(curRow, PORTFOLIO_PART_COLUMN + 1,          item.part / HUNDRED_PERCENT,              createPercentFormat(CELL_FONT_COLOR, false));
                doc.write(curRow, PORTFOLIO_YIELD_COLUMN + 1,         item.yield,                               createRubleFormat(itemYieldForegroundRole(item).value<QBrush>().color(), true, 2));
                doc.write(curRow, PORTFOLIO_YIELD_PERCENT_COLUMN + 1, item.yieldPercent / HUNDRED_PERCENT,      createPercentFormat(itemYieldPercentForegroundRole(item).value<QBrush>().color(), true));
                doc.write(curRow, PORTFOLIO_DAILY_YIELD_COLUMN + 1,   item.dailyYieldPercent / HUNDRED_PERCENT, createPercentFormat(itemDailyYieldForegroundRole(item).value<QBrush>().color(), true));
                // clang-format on
            }
            else
            {
                // clang-format off
                doc.write(curRow, PORTFOLIO_NAME_COLUMN + 1,          item.instrumentName,         cellStyle);
                doc.write(curRow, PORTFOLIO_AVAILABLE_COLUMN + 1,     item.available,              cellStyle);
                doc.write(curRow, PORTFOLIO_PRICE_COLUMN + 1,         "",                          cellStyle);
                doc.write(curRow, PORTFOLIO_AVG_PRICE_COLUMN + 1,     "",                          cellStyle);
                doc.write(curRow, PORTFOLIO_COST_COLUMN + 1,          item.cost,                   createRubleFormat(CELL_FONT_COLOR, false, 2));
                doc.write(curRow, PORTFOLIO_PART_COLUMN + 1,          item.part / HUNDRED_PERCENT, createPercentFormat(CELL_FONT_COLOR, false));
                doc.write(curRow, PORTFOLIO_YIELD_COLUMN + 1,         "",                          cellStyle);
                doc.write(curRow, PORTFOLIO_YIELD_PERCENT_COLUMN + 1, "",                          cellStyle);
                doc.write(curRow, PORTFOLIO_DAILY_YIELD_COLUMN + 1,   "",                          cellStyle);
                // clang-format on
            }

            ++curRow;
        }
    }
}

QXlsx::Format PortfolioTreeModel::createRubleFormat(const QColor& color, bool withPlus, int precision) const
{
    QXlsx::Format res;

    if (withPlus)
    {
        res.setNumberFormat(QString("+0.%1 \u20BD;-0.%1 \u20BD;0.%1 \u20BD").arg("", precision, '0'));
    }
    else
    {
        res.setNumberFormat(QString("0.%1 \u20BD").arg("", precision, '0'));
    }

    res.setFillPattern(QXlsx::Format::PatternSolid);
    res.setBorderStyle(QXlsx::Format::BorderThin);
    res.setPatternBackgroundColor(CELL_BACKGROUND_COLOR);
    res.setFontColor(color);

    return res;
}

QXlsx::Format PortfolioTreeModel::createPercentFormat(const QColor& color, bool withPlus) const
{
    QXlsx::Format res;

    if (withPlus)
    {
        res.setNumberFormat("+0.00%;-0.00%;0.00%");
    }
    else
    {
        res.setNumberFormat("0.00%");
    }

    res.setFillPattern(QXlsx::Format::PatternSolid);
    res.setBorderStyle(QXlsx::Format::BorderThin);
    res.setPatternBackgroundColor(CELL_BACKGROUND_COLOR);
    res.setFontColor(color);

    return res;
}

static void fillItemsIndeciesForParallel(
    QThread* parentThread, int /*threadId*/, int* res, int /*size*/, int start, int end, void* /*additionalArgs*/
)
{
    for (int i = start; i < end && !parentThread->isInterruptionRequested(); ++i)
    {
        res[i] = i;
    }
}

struct MergeSortedItemsInfo
{
    explicit MergeSortedItemsInfo(const QList<PortfolioItem>& _items, const QList<int>& _sortedIndecies)
    {
        itemsArray    = _items.constData();
        indeciesArray = _sortedIndecies.constData();
    }

    const PortfolioItem* itemsArray;
    const int*           indeciesArray;
};

static void mergeSortedItemsForParallel(
    QThread* parentThread, int /*threadId*/, PortfolioItem* res, int /*size*/, int start, int end, void* additionalArgs
)
{
    const MergeSortedItemsInfo* mergeSortedItemsInfo = reinterpret_cast<MergeSortedItemsInfo*>(additionalArgs);

    const PortfolioItem* itemsArray    = mergeSortedItemsInfo->itemsArray;
    const int*           indeciesArray = mergeSortedItemsInfo->indeciesArray;

    for (int i = start; i < end && !parentThread->isInterruptionRequested(); ++i)
    {
        res[i] = itemsArray[indeciesArray[i]];
    }
}

void PortfolioTreeModel::sortCategory(QList<PortfolioItem>* items)
{
    QList<int> itemsIndecies;
    itemsIndecies.resizeForOverwrite(items->size());
    processInParallel(QThread::currentThread(), itemsIndecies, fillItemsIndeciesForParallel);

    if (mSortOrder == Qt::AscendingOrder)
    {
        if (mSortColumn == PORTFOLIO_NAME_COLUMN)
        {
            const PortfolioTreeNameLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_AVAILABLE_COLUMN)
        {
            const PortfolioTreeAvailableLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_PRICE_COLUMN)
        {
            const PortfolioTreePriceLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_AVG_PRICE_COLUMN)
        {
            const PortfolioTreeAvgPriceLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_COST_COLUMN)
        {
            const PortfolioTreeCostLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_PART_COLUMN)
        {
            const PortfolioTreePartLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_YIELD_COLUMN)
        {
            const PortfolioTreeYieldLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_YIELD_PERCENT_COLUMN)
        {
            const PortfolioTreeYieldPercentLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_DAILY_YIELD_COLUMN)
        {
            const PortfolioTreeDailyYieldLessThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
    }
    else
    {
        if (mSortColumn == PORTFOLIO_NAME_COLUMN)
        {
            const PortfolioTreeNameGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_AVAILABLE_COLUMN)
        {
            const PortfolioTreeAvailableGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_PRICE_COLUMN)
        {
            const PortfolioTreePriceGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_AVG_PRICE_COLUMN)
        {
            const PortfolioTreeAvgPriceGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_COST_COLUMN)
        {
            const PortfolioTreeCostGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_PART_COLUMN)
        {
            const PortfolioTreePartGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_YIELD_COLUMN)
        {
            const PortfolioTreeYieldGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_YIELD_PERCENT_COLUMN)
        {
            const PortfolioTreeYieldPercentGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
        else if (mSortColumn == PORTFOLIO_DAILY_YIELD_COLUMN)
        {
            const PortfolioTreeDailyYieldGreaterThan cmp(items);

            std::stable_sort(std::execution::par, itemsIndecies.begin(), itemsIndecies.end(), cmp);
        }
    }

    QList<PortfolioItem> newItems;
    newItems.resizeForOverwrite(items->size());

    MergeSortedItemsInfo mergeSortedItemsInfo(*items, itemsIndecies);
    processInParallel(QThread::currentThread(), newItems, mergeSortedItemsForParallel, &mergeSortedItemsInfo);

    *items = newItems;
}

struct ReverseItemsInfo
{
    explicit ReverseItemsInfo(const QList<PortfolioItem>& _items)
    {
        itemsArray = _items.constData();
    }

    const PortfolioItem* itemsArray;
};

static void reverseItemsForParallel(
    QThread* parentThread, int /*threadId*/, PortfolioItem* res, int size, int start, int end, void* additionalArgs
)
{
    const ReverseItemsInfo* reverseItemsInfo = reinterpret_cast<ReverseItemsInfo*>(additionalArgs);

    const PortfolioItem* itemsArray = reverseItemsInfo->itemsArray;

    for (int i = start; i < end && !parentThread->isInterruptionRequested(); ++i)
    {
        res[i] = itemsArray[size - i - 1];
    }
}

void PortfolioTreeModel::reverseCategory(QList<PortfolioItem>* items)
{
    QList<PortfolioItem> newItems;
    newItems.resizeForOverwrite(items->size());

    ReverseItemsInfo reverseItemsInfo(*items);
    processInParallel(QThread::currentThread(), newItems, reverseItemsForParallel, &reverseItemsInfo);

    *items = newItems;
}

void PortfolioTreeModel::updatePriceInCategory(PortfolioCategoryItem* category, bool updateAllowed)
{
    for (int i = 0; i < category->items.size(); ++i)
    {
        PortfolioItem& item = category->items[i]; // clazy:exclude=detaching-member

        if (mLastPricesUpdates.contains(item.instrumentId))
        {
            item.price = mLastPricesUpdates.value(item.instrumentId);

            if (category->name == mBondString)
            {
                mInstrumentsStorage->readLock();
                Instrument instrument = mInstrumentsStorage->getInstruments().value(item.instrumentId);
                mInstrumentsStorage->readUnlock();

                instrument.resetIfNotFound(item.instrumentId);

                item.price *= instrument.nominal;
            }

            const double currentCost = item.available * item.price;

            item.yield             = currentCost - item.cost;
            item.yieldPercent      = item.available > 0 ? ((item.price / item.avgPriceFifo) * HUNDRED_PERCENT) - HUNDRED_PERCENT
                                                        : ((item.avgPriceFifo / item.price) * HUNDRED_PERCENT) - HUNDRED_PERCENT;
            item.dailyYield        = currentCost - item.costForDailyYield;
            item.dailyYieldPercent = item.available > 0
                                         ? ((item.price / item.priceForDailyYield) * HUNDRED_PERCENT) - HUNDRED_PERCENT
                                         : ((item.priceForDailyYield / item.price) * HUNDRED_PERCENT) - HUNDRED_PERCENT;

            if (updateAllowed)
            {
                emit dataChanged(
                    createIndex(i, PORTFOLIO_PRICE_COLUMN, category), createIndex(i, PORTFOLIO_PRICE_COLUMN, category)
                );
                emit dataChanged(
                    createIndex(i, PORTFOLIO_YIELD_COLUMN, category), createIndex(i, PORTFOLIO_DAILY_YIELD_COLUMN, category)
                );
            }
        }
    }
}

double PortfolioTreeModel::totalCost() const
{
    double res = 0.0;

    for (const PortfolioCategoryItem& category : mPortfolio.positions)
    {
        res += category.cost;
    }

    return res;
}

double PortfolioTreeModel::totalYield() const
{
    double res = 0.0;

    for (const PortfolioCategoryItem& category : mPortfolio.positions)
    {
        for (const PortfolioItem& item : category.items)
        {
            res += item.yield;
        }
    }

    return res;
}

double PortfolioTreeModel::totalDailyCost() const
{
    double res = 0.0;

    for (const PortfolioCategoryItem& category : mPortfolio.positions)
    {
        for (const PortfolioItem& item : category.items)
        {
            res += item.costForDailyYield;
        }
    }

    return res;
}

double PortfolioTreeModel::totalDailyYield() const
{
    double res = 0.0;

    for (const PortfolioCategoryItem& category : mPortfolio.positions)
    {
        for (const PortfolioItem& item : category.items)
        {
            res += item.dailyYield;
        }
    }

    return res;
}
