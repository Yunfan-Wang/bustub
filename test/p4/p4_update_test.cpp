#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Update, repeat) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int, b int)");
  Execute(db, "INSERT INTO items VALUES (1, 10), (2, 20)");
  auto table = db.catalog_->GetTable("items");
  auto *old = db.txn_manager_->Begin();
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = a + 1, b = a", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET b = b + 1", out, writer));
  EXPECT_EQ(2, writer->GetUndoLogNum());
  TableHeapEntryNoMoreThan(db, table.get(), 2);
  WithTxn(writer, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{2, 2}, {3, 3}}));
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{1, 10}, {2, 20}}));
  ASSERT_TRUE(db.txn_manager_->Commit(writer));
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{1, 10}, {2, 20}}));
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{2, 2}, {3, 3}}));
}

TEST(P4Update, conflict) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  Execute(db, "INSERT INTO items VALUES (1)");
  auto *old = db.txn_manager_->Begin();
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 2", out, writer));
  ASSERT_TRUE(db.txn_manager_->Commit(writer));
  EXPECT_FALSE(db.ExecuteSqlTxn("UPDATE items SET a = 3", out, old));
  EXPECT_EQ(TransactionState::TAINTED, old->GetTransactionState());
  EXPECT_EQ(0, old->GetUndoLogNum());
}

}  // namespace bustub
