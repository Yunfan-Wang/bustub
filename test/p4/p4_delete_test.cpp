#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Delete, history) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  Execute(db, "INSERT INTO items VALUES (4)");
  auto *old = db.txn_manager_->Begin();
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 5", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("DELETE FROM items", out, writer));
  EXPECT_EQ(1, writer->GetUndoLogNum());
  WithTxn(writer, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{}));
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{4}}));
  ASSERT_TRUE(db.txn_manager_->Commit(writer));
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{4}}));
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{}));
}

TEST(P4Delete, owninsert) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("INSERT INTO items VALUES (1)", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 2", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("DELETE FROM items", out, writer));
  EXPECT_EQ(0, writer->GetUndoLogNum());
  ASSERT_TRUE(db.txn_manager_->Commit(writer));
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{}));
  auto table = db.catalog_->GetTable("items");
  TableHeapEntryNoMoreThan(db, table.get(), 1);
}

}  // namespace bustub
