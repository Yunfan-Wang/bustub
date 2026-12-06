//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// update_executor.cpp
//
// Identification: src/execution/update_executor.cpp
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#include <memory>
#include "common/macros.h"

#include "execution/executors/update_executor.h"
#include <utility>

#include "concurrency/transaction_manager.h"
#include "execution/execution_common.h"

#include "type/value_factory.h"

namespace bustub {

/**
 * Construct a new UpdateExecutor instance.
 * @param exec_ctx The executor context
 * @param plan The update plan to be executed
 * @param child_executor The child executor that feeds the update
 */
UpdateExecutor::UpdateExecutor(ExecutorContext *exec_ctx, const UpdatePlanNode *plan,
                               std::unique_ptr<AbstractExecutor> &&child_executor)
    : AbstractExecutor(exec_ctx), plan_(plan), child_executor_(std::move(child_executor)) {}

/** Initialize the update */
void UpdateExecutor::Init() {
  child_executor_->Init();
  finished_ = false;
}

/**
 * Yield the number of rows updated in the table.
 * @param[out] tuple_batch The tuple batch with one integer indicating the number of rows updated in the table
 * @param[out] rid_batch The next tuple RID batch produced by the update (ignore, not used)
 * @param batch_size The number of tuples to be included in the batch (default: BUSTUB_BATCH_SIZE)
 * @return `true` if a tuple was produced, `false` if there are no more tuples
 *
 * NOTE: UpdateExecutor::Next() does not use the `rid_batch` out-parameter.
 * NOTE: UpdateExecutor::Next() returns true with the number of updated rows produced only once.
 */
auto UpdateExecutor::Next(std::vector<bustub::Tuple> *tuple_batch, std::vector<bustub::RID> *rid_batch,
                          size_t batch_size) -> bool {
    tuple_batch->clear();
  rid_batch->clear();
  if (finished_ || batch_size == 0) {
    return false;
  }

  auto catalog = exec_ctx_->GetCatalog();
  auto table = catalog->GetTable(plan_->GetTableOid());
  auto txn = exec_ctx_->GetTransaction();
  std::vector<Tuple> tuples;
  std::vector<RID> rids;
  int32_t affected = 0;

  std::vector<std::pair<RID, Tuple>> pending;
  while (child_executor_->Next(&tuples, &rids, batch_size)) {
    for (size_t i = 0; i < tuples.size(); i++) {
      pending.emplace_back(rids[i], std::move(tuples[i]));
    }
  }
  for (const auto &[rid, tuple] : pending) {
    std::vector<Value> values;
    values.reserve(plan_->target_expressions_.size());
    for (const auto &expr : plan_->target_expressions_) {
      values.push_back(expr->Evaluate(&tuple, table->schema_));
    }
    Tuple replacement(values, &table->schema_);
    if (ModifyTuple(exec_ctx_->GetTransactionManager(), table.get(), txn, rid, &replacement)) {
      affected++;
    }
  }

  tuple_batch->emplace_back(std::vector<Value>{ValueFactory::GetIntegerValue(affected)}, &GetOutputSchema());
  finished_ = true;
  return true;
}

}  // namespace bustub
