#include "src/domain/instrument/instrument.h"

#include "src/utils/exception/exception.h"



constexpr double DOUBLE_EPSILON = 0.0001;



Instrument::Instrument() :
    ticker(),
    name(),
    lot(),
    nominal(),
    pricePrecision(),
    minPriceIncrement()
{
}

void Instrument::resetIfNotFound(const QString& instrumentId)
{
    if (ticker == "" || name == "")
    {
        ticker         = instrumentId;
        name           = "?????";
        lot            = 1;
        nominal        = 1.0;
        pricePrecision = 2;
    }
}

static void instrumentTickerParse(Instrument* instrument, simdjson::ondemand::value value)
{
    const std::string_view valueStr = value.get_string();
    instrument->ticker              = QString::fromUtf8(valueStr.data(), valueStr.size());
}

static void instrumentNameParse(Instrument* instrument, simdjson::ondemand::value value)
{
    const std::string_view valueStr = value.get_string();
    instrument->name                = QString::fromUtf8(valueStr.data(), valueStr.size());
}

static void instrumentLotParse(Instrument* instrument, simdjson::ondemand::value value)
{
    instrument->lot = value.get_int64();
}

static void instrumentNominalParse(Instrument* instrument, simdjson::ondemand::value value)
{
    instrument->nominal = value.get_double_in_string();
}

static void instrumentPricePrecisionParse(Instrument* instrument, simdjson::ondemand::value value)
{
    instrument->pricePrecision = value.get_int64();
}

static void instrumentMinPriceIncrementParse(Instrument* instrument, simdjson::ondemand::value value)
{
    instrument->minPriceIncrement.fromJsonObject(value.get_object());
}

static void instrumentThrowParseException(
    Instrument* /*instrument*/, simdjson::ondemand::value /*value*/ // clazy:exclude=function-args-by-ref
)
{
    throwException("Unknown parameter");
}

using ParseHandler = void (*)(Instrument* instrument, simdjson::ondemand::value value);

// clang-format off
static const QMap<std::string_view, ParseHandler> PARSE_HANDLER{ // clazy:exclude=non-pod-global-static
    {"ticker",            instrumentTickerParse           },
    {"name",              instrumentNameParse             },
    {"lot",               instrumentLotParse              },
    {"nominal",           instrumentNominalParse          },
    {"pricePrecision",    instrumentPricePrecisionParse   },
    {"minPriceIncrement", instrumentMinPriceIncrementParse}
};
// clang-format on

void Instrument::fromJsonObject(simdjson::ondemand::object jsonObject) // clazy:exclude=function-args-by-ref
{
    for (simdjson::ondemand::field field : jsonObject)
    {
        const std::string_view key          = field.escaped_key();
        ParseHandler           parseHandler = PARSE_HANDLER.value(key, instrumentThrowParseException);

        parseHandler(this, field.value());
    }
}

QJsonObject Instrument::toJsonObject() const
{
    QJsonObject res;

    // clang-format off
    res.insert("ticker",            ticker);
    res.insert("name",              name);
    res.insert("lot",               lot);
    res.insert("nominal",           QString::number(nominal, 'f', 5));
    res.insert("pricePrecision",    pricePrecision);
    res.insert("minPriceIncrement", minPriceIncrement.toJsonObject());
    // clang-format on

    return res;
}

bool operator==(const Instrument& lhs, const Instrument& rhs)
{
    return lhs.ticker == rhs.ticker &&
           lhs.name == rhs.name &&
           lhs.lot == rhs.lot &&
           qAbs(lhs.nominal - rhs.nominal) < DOUBLE_EPSILON &&
           lhs.pricePrecision == rhs.pricePrecision &&
           lhs.minPriceIncrement == rhs.minPriceIncrement;
}
