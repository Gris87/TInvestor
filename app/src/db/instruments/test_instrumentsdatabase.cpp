#include "src/db/instruments/instrumentsdatabase.h"

#include <QCoreApplication>
#include <gtest/gtest.h>

#include "src/utils/fs/dir/idir_mock.h"
#include "src/utils/fs/dir/idirfactory_mock.h"
#include "src/utils/fs/file/ifile_mock.h"
#include "src/utils/fs/file/ifilefactory_mock.h"



using ::testing::InSequence;
using ::testing::NotNull;
using ::testing::Return;
using ::testing::StrictMock;



class Test_InstrumentsDatabase : public ::testing::Test
{
protected:
    void SetUp() override
    {
        const InSequence seq;

        appDir = qApp->applicationDirPath();

        StrictMock<DirMock>* dirMock = new StrictMock<DirMock>(); // Will be deleted in InstrumentsDatabase constructor
        dirFactoryMock               = new StrictMock<DirFactoryMock>();
        fileFactoryMock              = new StrictMock<FileFactoryMock>();

        EXPECT_CALL(*dirFactoryMock, newInstance(QString())).WillOnce(Return(std::shared_ptr<IDir>(dirMock)));
        EXPECT_CALL(*dirMock, mkpath(appDir + "/data/instruments")).WillOnce(Return(true));

        database = new InstrumentsDatabase(dirFactoryMock, fileFactoryMock);

        fillWithData();
    }

    void fillWithData()
    {
        const QString instrumentsStr =
            "{"
            "    \"aaaaa\": {\"ticker\": \"BANA\", \"name\": \"Banana\",       \"lot\": 1,  \"nominal\": \"9.0\", "
            "\"pricePrecision\": 2, \"minPriceIncrement\": {\"units\": 0, \"nano\": 100000000}},"
            "    \"bbbbb\": {\"ticker\": \"BODO\", \"name\": \"BODO NE BODO\", \"lot\": 5,  \"nominal\": \"8.0\", "
            "\"pricePrecision\": 3, \"minPriceIncrement\": {\"units\": 0, \"nano\": 1000000}},"
            "    \"ccccc\": {\"ticker\": \"ZARA\", \"name\": \"Zaraza\",       \"lot\": 10, \"nominal\": \"7.0\", "
            "\"pricePrecision\": 4, \"minPriceIncrement\": {\"units\": 0, \"nano\": 500000}}"
            "}";

        testInstruments = instrumentsStr.toUtf8();
    }

    void TearDown() override
    {
        delete database;
        delete dirFactoryMock;
        delete fileFactoryMock;
    }

    InstrumentsDatabase*         database;
    StrictMock<DirFactoryMock>*  dirFactoryMock;
    StrictMock<FileFactoryMock>* fileFactoryMock;
    QString                      appDir;
    QByteArray                   testInstruments;
};



TEST_F(Test_InstrumentsDatabase, Test_constructor_and_destructor)
{
}

TEST_F(Test_InstrumentsDatabase, Test_readInstruments)
{
    const InSequence seq;

    StrictMock<FileMock>* fileMock1 = new StrictMock<FileMock>(); // Will be deleted in readInstruments

    EXPECT_CALL(*fileFactoryMock, newInstance(QString(appDir + "/data/instruments/instruments.json")))
        .WillOnce(Return(std::shared_ptr<IFile>(fileMock1)));

    EXPECT_CALL(*fileMock1, open(QIODevice::OpenMode(QIODevice::ReadOnly))).WillOnce(Return(true));
    EXPECT_CALL(*fileMock1, readAll()).WillOnce(Return("{Bad content ::::: 555"));
    EXPECT_CALL(*fileMock1, close());

    Instruments instruments = database->readInstruments();

    ASSERT_EQ(instruments.size(), 0);

    StrictMock<FileMock>* fileMock2 = new StrictMock<FileMock>(); // Will be deleted in readInstruments

    EXPECT_CALL(*fileFactoryMock, newInstance(QString(appDir + "/data/instruments/instruments.json")))
        .WillOnce(Return(std::shared_ptr<IFile>(fileMock2)));

    EXPECT_CALL(*fileMock2, open(QIODevice::OpenMode(QIODevice::ReadOnly))).WillOnce(Return(true));
    EXPECT_CALL(*fileMock2, readAll()).WillOnce(Return(testInstruments));
    EXPECT_CALL(*fileMock2, close());

    instruments = database->readInstruments();

    // clang-format off
    ASSERT_EQ(instruments.size(),                     3);
    ASSERT_EQ(instruments["aaaaa"].ticker,            "BANA");
    ASSERT_EQ(instruments["aaaaa"].name,              "Banana");
    ASSERT_EQ(instruments["aaaaa"].lot,               1);
    ASSERT_NEAR(instruments["aaaaa"].nominal,         9.0, 0.0001);
    ASSERT_EQ(instruments["aaaaa"].pricePrecision,    2);
    ASSERT_EQ(instruments["aaaaa"].minPriceIncrement, Quotation(0, 100000000));
    ASSERT_EQ(instruments["bbbbb"].ticker,            "BODO");
    ASSERT_EQ(instruments["bbbbb"].name,              "BODO NE BODO");
    ASSERT_EQ(instruments["bbbbb"].lot,               5);
    ASSERT_NEAR(instruments["bbbbb"].nominal,         8.0, 0.0001);
    ASSERT_EQ(instruments["bbbbb"].pricePrecision,    3);
    ASSERT_EQ(instruments["bbbbb"].minPriceIncrement, Quotation(0, 1000000));
    ASSERT_EQ(instruments["ccccc"].ticker,            "ZARA");
    ASSERT_EQ(instruments["ccccc"].name,              "Zaraza");
    ASSERT_EQ(instruments["ccccc"].lot,               10);
    ASSERT_NEAR(instruments["ccccc"].nominal,         7.0, 0.0001);
    ASSERT_EQ(instruments["ccccc"].pricePrecision,    4);
    ASSERT_EQ(instruments["ccccc"].minPriceIncrement, Quotation(0, 500000));
    // clang-format on
}

TEST_F(Test_InstrumentsDatabase, Test_writeInstruments)
{
    const InSequence seq;

    Instruments instruments;

    Instrument instrument1;
    Instrument instrument2;
    Instrument instrument3;

    instrument1.ticker            = "BANA";
    instrument1.name              = "Banana";
    instrument1.lot               = 1;
    instrument1.nominal           = 9.0;
    instrument1.pricePrecision    = 2;
    instrument1.minPriceIncrement = Quotation(0, 100000000);

    instrument2.ticker            = "BODO";
    instrument2.name              = "BODO NE BODO";
    instrument2.lot               = 5;
    instrument2.nominal           = 8.0;
    instrument2.pricePrecision    = 3;
    instrument2.minPriceIncrement = Quotation(0, 1000000);

    instrument3.ticker            = "ZARA";
    instrument3.name              = "Zaraza";
    instrument3.lot               = 10;
    instrument3.nominal           = 7.0;
    instrument3.pricePrecision    = 4;
    instrument3.minPriceIncrement = Quotation(0, 500000);

    instruments["aaaaa"] = instrument1;
    instruments["bbbbb"] = instrument2;
    instruments["ccccc"] = instrument3;

    const QString instrumentsStr =
        R"({"aaaaa":{"lot":1,"minPriceIncrement":{"nano":100000000,"units":0},"name":"Banana","nominal":"9.00000","pricePrecision":2,"ticker":"BANA"},"bbbbb":{"lot":5,"minPriceIncrement":{"nano":1000000,"units":0},"name":"BODO NE BODO","nominal":"8.00000","pricePrecision":3,"ticker":"BODO"},"ccccc":{"lot":10,"minPriceIncrement":{"nano":500000,"units":0},"name":"Zaraza","nominal":"7.00000","pricePrecision":4,"ticker":"ZARA"}})";
    const QByteArray instrumentsBytes = instrumentsStr.toUtf8();

    StrictMock<FileMock>* fileMock = new StrictMock<FileMock>(); // Will be deleted in writeInstruments

    EXPECT_CALL(*fileFactoryMock, newInstance(QString(appDir + "/data/instruments/instruments.json")))
        .WillOnce(Return(std::shared_ptr<IFile>(fileMock)));

    EXPECT_CALL(*fileMock, open(QIODevice::OpenMode(QIODevice::WriteOnly))).WillOnce(Return(true));
    EXPECT_CALL(*fileMock, write(instrumentsBytes)).WillOnce(Return(instrumentsBytes.size()));
    EXPECT_CALL(*fileMock, close());

    database->writeInstruments(instruments);
}
