#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Abort, history) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  Execute(db, "INSERT INTO items VALUES (4)");
  auto *old = db.txn_manager_->Begin();
  Execute(db, "UPDATE items SET a = 5");
  auto table = db.catalog_->GetTable("items");
  auto rid = table->table_->MakeIterator().GetRID();
  auto previous = db.txn_manager_->GetUndoLink(rid);
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 6", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 7", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("DELETE FROM items", out, writer));
  EXPECT_EQ(1, writer->GetUndoLogNum());
  db.txn_manager_->Abort(writer);
  EXPECT_EQ(TransactionState::ABORTED, writer->GetTransactionState());
  auto link = db.txn_manager_->GetUndoLink(rid);
  ASSERT_TRUE(link.has_value());
  EXPECT_EQ(previous->prev_txn_, link->prev_txn_);
  EXPECT_EQ(previous->prev_log_idx_, link->prev_log_idx_);
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{4}}));
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{5}}));
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 8", out, reader));
  ASSERT_TRUE(db.txn_manager_->Commit(reader));
}

TEST(P4Abort, partial) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int, b int)");
  Execute(db, "INSERT INTO items VALUES (1, 10), (2, 20)");
  auto *first = db.txn_manager_->Begin();
  auto *second = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET b = 21 WHERE a = 2", out, first));
  EXPECT_FALSE(db.ExecuteSqlTxn("UPDATE items SET b = b + 100", out, second));
  ASSERT_EQ(TransactionState::TAINTED, second->GetTransactionState());
  db.txn_manager_->Abort(second);
  WithTxn(first, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{1, 10}, {2, 21}}));
  db.txn_manager_->Abort(first);
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{1, 10}, {2, 20}}));
}

TEST(P4Abort, fresh) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("INSERT INTO items VALUES (1)", out, writer));
  ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET a = 2", out, writer));
  db.txn_manager_->Abort(writer);
  auto table = db.catalog_->GetTable("items");
  auto [meta, tuple] = table->table_->MakeIterator().GetTuple();
  EXPECT_EQ(0, meta.ts_);
  EXPECT_TRUE(meta.is_deleted_);
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{}));
}

}  // namespace bustub
