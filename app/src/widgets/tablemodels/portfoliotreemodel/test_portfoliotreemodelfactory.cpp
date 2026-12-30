#include "src/widgets/tablemodels/portfoliotreemodel/portfoliotreemodelfactory.h"

#include <gtest/gtest.h>

#include "src/storage/instruments/iinstrumentsstorage_mock.h"



using ::testing::StrictMock;



class Test_PortfolioTreeModelFactory : public ::testing::Test
{
protected:
    void SetUp() override
    {
        factory = new PortfolioTreeModelFactory();
    }

    void TearDown() override
    {
        delete factory;
    }

    PortfolioTreeModelFactory* factory;
};



TEST_F(Test_PortfolioTreeModelFactory, Test_constructor_and_destructor)
{
}

TEST_F(Test_PortfolioTreeModelFactory, Test_newInstance)
{
    StrictMock<InstrumentsStorageMock> instrumentsStorageMock;

    const IPortfolioTreeModel* model = factory->newInstance(&instrumentsStorageMock, nullptr);
    ASSERT_TRUE(model != nullptr);

    delete model;
}
