#include "../txn/txn_common.h"

namespace bustub {

TEST(P4IndexScan, versions) {
  BusTubInstance db;
  EnsureIndexScan(db);
  Execute(db, "CREATE TABLE items(a int primary key, b int)");
  Execute(db, "INSERT INTO items VALUES (7, 10)");
  auto *old = db.txn_manager_->Begin();
  Execute(db, "DELETE FROM items WHERE a = 7");
  auto *gap = db.txn_manager_->Begin();
  Execute(db, "INSERT INTO items VALUES (7, 20)");
  WithTxn(old, QueryShowResult(db, _var, _txn, "SELECT b FROM items WHERE a = 7", IntResult{{10}}));
  WithTxn(gap, QueryShowResult(db, _var, _txn, "SELECT b FROM items WHERE a = 7", IntResult{}));
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT b FROM items WHERE a = 7", IntResult{{20}}));
  TableHeapEntryNoMoreThan(db, db.catalog_->GetTable("items").get(), 1);
}

}  // namespace bustub
