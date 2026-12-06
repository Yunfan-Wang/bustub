#include "../txn/txn_common.h"

namespace bustub {

TEST(P4PkInsert, duplicate) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int primary key, b int)");
  auto *writer = db.txn_manager_->Begin();
  StringVectorWriter out;
  ASSERT_TRUE(db.ExecuteSqlTxn("INSERT INTO items VALUES (7, 10)", out, writer));
  EXPECT_FALSE(db.ExecuteSqlTxn("INSERT INTO items VALUES (7, 20)", out, writer));
  EXPECT_EQ(TransactionState::TAINTED, writer->GetTransactionState());
  db.txn_manager_->Abort(writer);
  auto table = db.catalog_->GetTable("items");
  auto rid = table->table_->MakeIterator().GetRID();
  Execute(db, "INSERT INTO items VALUES (7, 30)");
  EXPECT_EQ(rid, table->table_->MakeIterator().GetRID());
  TableHeapEntryNoMoreThan(db, table.get(), 1);
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT b FROM items WHERE a = 7", IntResult{{30}}));
}

}  // namespace bustub
