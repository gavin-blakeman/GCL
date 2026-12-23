#include <gtest/gtest.h>

#undef TEST
#define TEST  // Used to exclude error reporting and avoid having to link GCL + others.

#include <vector>

#include "include/SQLWriter.h"


GTEST_TEST(sqlWriter_test, hasBindValues_select)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3, sqlQuery4;
  std::uint32_t ID;

  sqlQuery1.select({"ID"}).from("TBL_TEST").where("COL_TEXT", eq, ID);
  ASSERT_NO_THROW(sqlQuery1.hasBindValues());
  EXPECT_EQ(sqlQuery1.hasBindValues(), false);

  sqlQuery2.select({"ID"}).from("TBL_TEST").where("COL_TEXT", eq, sqlWriter::bindValue_t("test"));
  ASSERT_NO_THROW(sqlQuery2.hasBindValues());
  EXPECT_EQ(sqlQuery2.hasBindValues(), true);

  sqlQuery3.select({"ID"}).from("TBL_TEST").where(where_v(where_v("COL_TEXT", eq, sqlWriter::bindValue_t("test")),
                                                          AND,
                                                          where_v("COL_TEXT", eq, "tesxt")));
  ASSERT_NO_THROW(sqlQuery3.hasBindValues());
  EXPECT_EQ(sqlQuery3.hasBindValues(), true);

  sqlQuery4.select({"ID"}).from("TBL_TEST").where(where_v(where_v("COL_TEXT", eq, "test"),
                                                          AND,
                                                          where_v("COL_TEXT", eq, "tesxt")));
  ASSERT_NO_THROW(sqlQuery4.hasBindValues());
  EXPECT_EQ(sqlQuery4.hasBindValues(), false);
}

GTEST_TEST(sqlWriter_test, hasBindValues_delete)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3, sqlQuery4;
  std::uint32_t ID;

  sqlQuery1.deleteFrom({"ID"}).where("COL_TEXT", eq, ID);
  ASSERT_NO_THROW(sqlQuery1.hasBindValues());
  EXPECT_EQ(sqlQuery1.hasBindValues(), false);

  sqlQuery2.deleteFrom({"ID"}).where("COL_TEXT", eq, sqlWriter::bindValue_t("test"));
  ASSERT_NO_THROW(sqlQuery2.hasBindValues());
  EXPECT_EQ(sqlQuery2.hasBindValues(), true);

  sqlQuery3.deleteFrom({"ID"}).where(where_v(where_v("COL_TEXT", eq, sqlWriter::bindValue_t("test")),
                                                          AND,
                                                          where_v("COL_TEXT", eq, "tesxt")));
  ASSERT_NO_THROW(sqlQuery3.hasBindValues());
  EXPECT_EQ(sqlQuery3.hasBindValues(), true);

  sqlQuery4.deleteFrom({"ID"}).where(where_v(where_v("COL_TEXT", eq, "test"),
                                                          AND,
                                                          where_v("COL_TEXT", eq, "tesxt")));
  ASSERT_NO_THROW(sqlQuery4.hasBindValues());
  EXPECT_EQ(sqlQuery4.hasBindValues(), false);
}

GTEST_TEST(sqlWriter_test, hasBindValues_update)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3;
  std::uint32_t ID;
  std::string test;

  sqlQuery1.update("TBL").set({
    {"COL1", ID},
    {"COL2", ID},
    {"COL3", ID},
    {"COL4", ID},
  }).where("Test", eq, ID);
  ASSERT_NO_THROW(sqlQuery1.hasBindValues());
  EXPECT_EQ(sqlQuery1.hasBindValues(), false);

  sqlQuery2.update("TBL").set({
    {"COL1", sqlWriter::bindValue_t(test)},
    {"COL2", test},
    {"COL3", ID},
    {"COL4", ID},
  }).where("Test", eq, ID);
  ASSERT_NO_THROW(sqlQuery2.hasBindValues());
  EXPECT_EQ(sqlQuery2.hasBindValues(), true);

  sqlQuery3.update("TBL").set({
    {"COL1", "Test"},
    {"COL2", test},
    {"COL3", ID},
    {"COL4", ID},
  }).where("Test", eq, sqlWriter::bindValue_t(test));
  ASSERT_NO_THROW(sqlQuery3.hasBindValues());
  EXPECT_EQ(sqlQuery3.hasBindValues(), true);
}

GTEST_TEST(sqlWriter_test, hasBindValues_insert)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2;
  std::uint32_t ID;
  std::string test;

  sqlQuery1.insertInto("TBL", {"COL1", "COL2", "COL3", "COL4", "COL5", "COL6"})
                .values({ {ID, ID, ID, ID, ID,ID}});
  ASSERT_NO_THROW(sqlQuery1.hasBindValues());
  EXPECT_EQ(sqlQuery1.hasBindValues(), false);

  sqlQuery2.insertInto("TBL", {"COL1", "COL2", "COL3", "COL4", "COL5", "COL6"})
                  .values({ {ID, sqlWriter::bindValue_t(test), ID, ID, "Text", ID}});
  ASSERT_NO_THROW(sqlQuery2.hasBindValues());
  EXPECT_EQ(sqlQuery2.hasBindValues(), true);
}

GTEST_TEST(sqlWriter_test, shouldParameterise_select)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3;
  std::uint32_t ID;

  sqlQuery1.select({"ID"}).from("TBL_TEST").where("COL_TEXT", eq, ID);
  ASSERT_NO_THROW(sqlQuery1.shouldParameterise());
  EXPECT_EQ(sqlQuery1.shouldParameterise(), false);

  sqlQuery2.select({"ID"}).from("TBL_TEST").where("COL_TEXT", eq, "test");
  ASSERT_NO_THROW(sqlQuery2.shouldParameterise());
  EXPECT_EQ(sqlQuery2.shouldParameterise(), true);

  sqlQuery3.select({"ID"}).from("TBL_TEST").where(where_v(where_v("COL_TEXT", eq, sqlWriter::bindValue_t("test")),
                                                          AND,
                                                          where_v("COL_TEXT", eq, "text")));
  ASSERT_NO_THROW(sqlQuery3.shouldParameterise());
  EXPECT_EQ(sqlQuery3.shouldParameterise(), true);
}

GTEST_TEST(sqlWriter_test, shouldParameterise_delete)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3;
  std::uint32_t ID;
  std::string test;

  sqlQuery1.deleteFrom({"ID"}).where("COL_TEXT", eq, ID);
  ASSERT_NO_THROW(sqlQuery1.shouldParameterise());
  EXPECT_EQ(sqlQuery1.shouldParameterise(), false);

  sqlQuery2.deleteFrom({"ID"}).where("COL_TEXT", eq, "test");
  ASSERT_NO_THROW(sqlQuery2.shouldParameterise());
  EXPECT_EQ(sqlQuery2.shouldParameterise(), true);

  sqlQuery3.deleteFrom({"ID"}).where(where_v(where_v("COL_TEXT", eq, sqlWriter::bindValue_t("test")),
                                                          AND,
                                                          where_v("COL_TEXT", eq, "text")));
  ASSERT_NO_THROW(sqlQuery3.shouldParameterise());
  EXPECT_EQ(sqlQuery3.shouldParameterise(), true);
}

GTEST_TEST(sqlWriter_test, shouldParameterise_update)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3;
  std::uint32_t ID;
  std::string test;

  sqlQuery1.update("TBL").set({
    {"COL1", ID},
    {"COL2", ID},
    {"COL3", ID},
    {"COL4", ID},
  }).where("Test", eq, ID);
  ASSERT_NO_THROW(sqlQuery1.shouldParameterise());
  EXPECT_EQ(sqlQuery1.shouldParameterise(), false);

  sqlQuery2.update("TBL").set({
    {"COL1", "Test"},
    {"COL2", test},
    {"COL3", ID},
    {"COL4", ID},
  }).where("Test", eq, ID);
  ASSERT_NO_THROW(sqlQuery2.shouldParameterise());
  EXPECT_EQ(sqlQuery2.shouldParameterise(), true);

  sqlQuery3.update("TBL").set({
    {"COL1", "Test"},
    {"COL2", test},
    {"COL3", ID},
    {"COL4", ID},
  }).where("Test", eq, "Test");

  ASSERT_NO_THROW(sqlQuery3.shouldParameterise());
  EXPECT_EQ(sqlQuery3.shouldParameterise(), true);
}

GTEST_TEST(sqlWriter_test, shouldParameterise_insert)
{
  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3;
  std::uint32_t ID;
  std::string test;

  sqlQuery1.insertInto("TBL", {"COL1", "COL2", "COL3", "COL4", "COL5", "COL6"})
          .values({ {ID, ID, ID, ID, ID,ID}});
  ASSERT_NO_THROW(sqlQuery1.shouldParameterise());
  EXPECT_EQ(sqlQuery1.shouldParameterise(), false);

  sqlQuery2.insertInto("TBL", {"COL1", "COL2", "COL3", "COL4", "COL5", "COL6"})
            .values({ {ID, ID, ID, ID, "Text", ID}});
  ASSERT_NO_THROW(sqlQuery2.shouldParameterise());
  EXPECT_EQ(sqlQuery2.shouldParameterise(), true);

  sqlQuery3.insertInto("TBL", {"COL1", "COL2", "COL3", "COL4", "COL5", "COL6"})
              .values({ {ID, test, ID, ID, "Text", ID}});
  ASSERT_NO_THROW(sqlQuery3.shouldParameterise());
  EXPECT_EQ(sqlQuery3.shouldParameterise(), true);
}

GTEST_TEST(sqlWriter_test, bindValues_insert)
{

  using namespace GCL;
  sqlWriter sqlQuery1, sqlQuery2, sqlQuery3;
  std::uint32_t ID = 1;
  std::string test;

  std::list<sqlWriter::bindParameter_t> rv;

  SCOPED_TRACE("Testing retrieval of bindValues from insert query.");

  sqlQuery1.insertInto("TBL", {"COL1", "COL2", "COL3", "COL4", "COL5", "COL6"})
          .values({ {ID++, ID++, ID++, ID++, ID++, ID } });

  ASSERT_NO_THROW(sqlQuery1.bindValues(rv));
  ID = 1;
  std::vector<uint32_t> tv = { ID++, ID++, ID++, ID++, ID++, ID };
  std::vector<uint32_t> rtv;

  // The RV is a vector of parameterValues_t, in itself a vector of parameters.

  for (auto &column: rv)
  {
    sqlWriter::parameterValues_t tempVal = std::get<sqlWriter::parameterValues_t>(column);
    for (auto &value: tempVal)
    {
      rtv.push_back(std::get<std::uint32_t>(value.get()));
    };
  }
  EXPECT_EQ(tv, rtv);
}

GTEST_TEST(sqlWriter_test, bindValues_update)
{
  using namespace GCL;
  sqlWriter sqlQuery1;
  [[maybe_unused]] std::uint32_t ID = 1;
  std::string test;

  std::vector<std::string> tv = { "STR1", "STR2", "STR3", "STR4", "STR5", "STR6"};
  auto i = tv.begin();

  std::list<sqlWriter::bindParameter_t> rv;

  SCOPED_TRACE("Testing retrieval of bindValues from update query.");

  sqlQuery1.update("TBL").set({ {"COL1", *i++}, {"COL2", *i++}, {"COL3", *i++}, {"COL4", *i++}, {"COL5", *i++}, {"COL6", *i}});

  ASSERT_NO_THROW(sqlQuery1.bindValues(rv));
  std::vector<std::string> rtv;
  for (auto &val: rv)
  {
    rtv.push_back(std::get<std::string>(std::get<sqlWriter::parameter_ref>(val).get()));
  }
  EXPECT_EQ(tv, rtv);
}

GTEST_TEST(sqlWriter_test, bindValues_select)
{
  using namespace GCL;
  sqlWriter sqlQuery1;
  [[maybe_unused]] std::uint32_t ID = 1;
  std::string test;
  std::list<sqlWriter::bindParameter_t> rv;

  SCOPED_TRACE("Testing retrieval of bindValues from update query.");

  sqlQuery1.select({"COL"}).from("TBL1").where("COL1", eq, "STR1");
  ASSERT_NO_THROW(sqlQuery1.bindValues(rv));
  EXPECT_EQ("STR1", std::get<std::string>(std::get<sqlWriter::parameter_ref>(rv.back()).get()));
}

GTEST_TEST(sqlWriter_test, tableName_test)
{
  using namespace GCL;

  sqlWriter::tableName_t table1("t");
  EXPECT_EQ(table1.tableDefinition(), "t");
  EXPECT_EQ(table1.table(), "t");

  sqlWriter::tableName_t table2("t", "a");
  EXPECT_EQ(table2.tableDefinition(), "t AS a");
  EXPECT_EQ(table2.table(), "a");
}

GTEST_TEST(sqlWriter_test, select_table_as)
{
  using namespace GCL;
  sqlWriter sqlQuery;

  sqlQuery.select({"*"}).from("table");
  EXPECT_EQ(sqlQuery.string(), "SELECT * FROM table");

  sqlQuery.resetQuery();
  sqlQuery.select({"*"}).from("table", "t");
  EXPECT_EQ(sqlQuery.string(), "SELECT * FROM table AS t");
}

