#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Insert, publish) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  auto *old = db.txn_manager_->Begin();
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("INSERT INTO items VALUES (7), (8)", out, writer));
  auto table = db.catalog_->GetTable("items");
  auto it = table->table_->MakeIterator();
  auto [meta, tuple] = it.GetTuple();
  EXPECT_EQ(writer->GetTransactionTempTs(), meta.ts_);
  EXPECT_EQ(2, writer->GetWriteSets().at(table->oid_).size());
  EXPECT_EQ(0, writer->GetUndoLogNum());
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{}));
  ASSERT_TRUE(db.txn_manager_->Commit(writer));
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{}));
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{7}, {8}}));
  EXPECT_EQ(writer->GetCommitTs(), table->table_->GetTupleMeta(it.GetRID()).ts_);
}

}  // namespace bustub
