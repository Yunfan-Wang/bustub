#include "../txn/txn_common.h"
#include "execution/executors/seq_scan_executor.h"
#include "execution/expressions/column_value_expression.h"
#include "execution/expressions/comparison_expression.h"
#include "execution/expressions/constant_value_expression.h"

namespace bustub {

TEST(P4Scan, filter) {
  BusTubInstance db;
  auto schema = ParseCreateStatement("a integer");
  auto table = db.catalog_->CreateTable(nullptr, "items", *schema);
  auto *reader = db.txn_manager_->Begin();
  auto *writer = db.txn_manager_->Begin();
  auto link = writer->AppendUndoLog({false, {true}, Tuple({Int(2)}, schema.get()), 0, {}});
  auto rid = table->table_->InsertTuple({writer->GetTransactionTempTs(), true}, Tuple({Int(9)}, schema.get()));
  ASSERT_TRUE(rid.has_value());
  db.txn_manager_->UpdateUndoLink(*rid, link);
  auto column = std::make_shared<ColumnValueExpression>(0, 0, schema->GetColumn(0));
  auto value = std::make_shared<ConstantValueExpression>(Int(2));
  auto filter = std::make_shared<ComparisonExpression>(column, value, ComparisonType::Equal);
  SeqScanPlanNode plan(std::make_shared<Schema>(*schema), table->oid_, table->name_, filter);
  ExecutorContext context(reader, db.catalog_.get(), db.buffer_pool_manager_.get(), db.txn_manager_.get(),
                          db.lock_manager_.get(), false);
  SeqScanExecutor scan(&context, &plan);
  std::vector<Tuple> rows;
  std::vector<RID> rids;
  for (int i = 0; i < 2; i++) {
    scan.Init();
    ASSERT_TRUE(scan.Next(&rows, &rids, 1));
    VerifyTuple(schema.get(), rows[0], {Int(2)});
    EXPECT_EQ(*rid, rids[0]);
    EXPECT_EQ(*rid, rows[0].GetRid());
    EXPECT_FALSE(scan.Next(&rows, &rids, 1));
  }
}

}  // namespace bustub
