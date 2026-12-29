#pragma once



#include <QJsonObject>

#include "src/domain/quotation/quotation.h"
#include "src/simdjson/simdjson_wrapped.h"



struct Instrument
{
    explicit Instrument();
    Instrument(const Instrument& another) = default;
    ~Instrument()                         = default;

    Instrument& operator=(const Instrument& another) = default;

    void resetIfNotFound(const QString& instrumentId);

    void fromJsonObject(simdjson::ondemand::object jsonObject); // clazy:exclude=function-args-by-ref

    [[nodiscard]]
    QJsonObject toJsonObject() const;

    QString   ticker;
    QString   name;
    qint32    lot;
    double    nominal;
    qint8     pricePrecision;
    Quotation minPriceIncrement;
};

using Instruments = QMap<QString, Instrument>; // UID => Instrument



bool operator==(const Instrument& lhs, const Instrument& rhs);
