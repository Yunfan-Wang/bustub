#include "../txn/txn_common.h"

namespace bustub {

TEST(P4PkUpdate, shift) {
  BusTubInstance db;
  EnsureIndexScan(db);
  Execute(db, "CREATE TABLE items(a int primary key, b int)");
  Execute(db, "INSERT INTO items VALUES (1, 10), (2, 20)");
  auto *old = db.txn_manager_->Begin();
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = a + 1", out, writer));
  WithTxn(writer, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{2, 10}, {3, 20}}));
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT b FROM items WHERE a = 2", IntResult{{20}}));
  db.txn_manager_->Abort(writer);
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{1, 10}, {2, 20}}));
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT b FROM items WHERE a = 3", IntResult{}));
}

TEST(P4PkUpdate, composite) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int, b int, c int, PRIMARY KEY(a, b))");
  Execute(db, "INSERT INTO items VALUES (1, 2, 10), (1, 3, 20)");
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  EXPECT_FALSE(db.ExecuteSqlTxn("UPDATE items SET b = 2", out, writer));
  EXPECT_EQ(TransactionState::TAINTED, writer->GetTransactionState());
  db.txn_manager_->Abort(writer);
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT c FROM items WHERE a = 1 AND b = 3", IntResult{{20}}));
}

}  // namespace bustub
