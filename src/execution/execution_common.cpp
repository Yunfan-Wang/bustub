//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// execution_common.cpp
//
// Identification: src/execution/execution_common.cpp
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#include "execution/execution_common.h"

#include "catalog/catalog.h"
#include "common/macros.h"
#include "concurrency/transaction_manager.h"
#include "fmt/core.h"
#include "storage/table/table_heap.h"
#include "type/value_factory.h"

namespace bustub {

TupleComparator::TupleComparator(std::vector<OrderBy> order_bys) : order_bys_(std::move(order_bys)) {}

/** TODO(P3): Implement the comparison method */
auto TupleComparator::operator()(const SortEntry &entry_a, const SortEntry &entry_b) const -> bool {
  for (size_t i = 0; i < order_bys_.size(); i++) {
    const auto &left = entry_a.first[i];
    const auto &right = entry_b.first[i];
    const auto &[dir, nulls, expr] = order_bys_[i];

    bool desc = dir == OrderByType::DESC;

    if (left.IsNull() && right.IsNull()) {
      continue;
    }

    if (left.IsNull() || right.IsNull()) {
      bool first = nulls == OrderByNullType::NULLS_FIRST || (nulls == OrderByNullType::DEFAULT && !desc);
      return left.IsNull() == first;
    }

    if (left.CompareEquals(right) == CmpBool::CmpTrue) {
      continue;
    }

    if (desc) {
      return left.CompareGreaterThan(right) == CmpBool::CmpTrue;
    }

    return left.CompareLessThan(right) == CmpBool::CmpTrue;
  }

  return false;
}

/**
 * Generate sort key for a tuple based on the order by expressions.
 *
 * TODO(P3): Implement this method.
 */
auto GenerateSortKey(const Tuple &tuple, const std::vector<OrderBy> &order_bys, const Schema &schema) -> SortKey {
  SortKey key;

  for (const auto &[dir, nulls, expr] : order_bys) {
    key.push_back(expr->Evaluate(&tuple, schema));
  }

  return key;
}

auto JoinTuple(const Tuple &left, const Schema &left_schema, const Tuple *right, const Schema &right_schema,
               const Schema &output_schema) -> Tuple {
  std::vector<Value> values;

  for (uint32_t i = 0; i < left_schema.GetColumnCount(); i++) {
    values.push_back(left.GetValue(&left_schema, i));
  }
  for (uint32_t i = 0; i < right_schema.GetColumnCount(); i++) {
    values.push_back(right == nullptr ? ValueFactory::GetNullValueByType(right_schema.GetColumn(i).GetType())
                                      : right->GetValue(&right_schema, i));
  }

  return {std::move(values), &output_schema};
}

/**
 * Above are all you need for P3.
 * You can ignore the remaining part of this file until P4.
 */

/**
 * @brief Reconstruct a tuple by applying the provided undo logs from the base tuple. All logs in the undo_logs are
 * applied regardless of the timestamp
 *
 * @param schema The schema of the base tuple and the returned tuple.
 * @param base_tuple The base tuple to start the reconstruction from.
 * @param base_meta The metadata of the base tuple.
 * @param undo_logs The list of undo logs to apply during the reconstruction, the front is applied first.
 * @return An optional tuple that represents the reconstructed tuple. If the tuple is deleted as the result, returns
 * std::nullopt.
 */
auto ReconstructTuple(const Schema *schema, const Tuple &base_tuple, const TupleMeta &base_meta,
                      const std::vector<UndoLog> &undo_logs) -> std::optional<Tuple> {
  std::vector<Value> values;
  for (uint32_t i = 0; i < schema->GetColumnCount(); i++) {
    values.push_back(base_tuple.GetValue(schema, i));
  }

  bool deleted = base_meta.is_deleted_;
  for (const auto &log : undo_logs) {
    deleted = log.is_deleted_;
    if (deleted) {
      continue;
    }

    std::vector<Column> columns;
    for (uint32_t i = 0; i < schema->GetColumnCount(); i++) {
      if (log.modified_fields_[i]) {
        columns.push_back(schema->GetColumn(i));
      }
    }

    Schema partial(columns);
    uint32_t pos = 0;
    for (uint32_t i = 0; i < schema->GetColumnCount(); i++) {
      if (log.modified_fields_[i]) {
        values[i] = log.tuple_.GetValue(&partial, pos++);
      }
    }
  }

  if (deleted) {
    return std::nullopt;
  }

  return Tuple(values, schema);
}

/**
 * @brief Collects the undo logs sufficient to reconstruct the tuple w.r.t. the txn.
 *
 * @param rid The RID of the tuple.
 * @param base_meta The metadata of the base tuple.
 * @param base_tuple The base tuple.
 * @param undo_link The undo link to the latest undo log.
 * @param txn The transaction.
 * @param txn_mgr The transaction manager.
 * @return An optional vector of undo logs to pass to ReconstructTuple(). std::nullopt if the tuple did not exist at the
 * time.
 */
auto CollectUndoLogs(RID rid, const TupleMeta &base_meta, const Tuple &base_tuple, std::optional<UndoLink> undo_link,
                     Transaction *txn, TransactionManager *txn_mgr) -> std::optional<std::vector<UndoLog>> {
  std::vector<UndoLog> logs;
  if (base_meta.ts_ <= txn->GetReadTs() || base_meta.ts_ == txn->GetTransactionTempTs()) {
    return logs;
  }

  while (undo_link.has_value() && undo_link->IsValid()) {
    auto log = txn_mgr->GetUndoLog(*undo_link);
    logs.push_back(log);

    if (log.ts_ <= txn->GetReadTs()) {
      return logs;
    }
    undo_link = log.prev_version_;
  }
  return std::nullopt;
}

/**
 * @brief Generates a new undo log as the transaction tries to modify this tuple at the first time.
 *
 * @param schema The schema of the table.
 * @param base_tuple The base tuple before the update, the one retrieved from the table heap. nullptr if the tuple is
 * deleted.
 * @param target_tuple The target tuple after the update. nullptr if this is a deletion.
 * @param ts The timestamp of the base tuple.
 * @param prev_version The undo link to the latest undo log of this tuple.
 * @return The generated undo log.
 */
auto GenerateNewUndoLog(const Schema *schema, const Tuple *base_tuple, const Tuple *target_tuple, timestamp_t ts,
                        UndoLink prev_version) -> UndoLog {
  UndoLog log;

  log.is_deleted_ = base_tuple == nullptr;
  log.ts_ = ts;
  log.prev_version_ = prev_version;

  log.modified_fields_.resize(schema->GetColumnCount(), false);
  std::vector<Column> columns;
  std::vector<Value> values;
  
  if (base_tuple != nullptr) {
    for (uint32_t i = 0; i < schema->GetColumnCount(); i++) {
      auto value = base_tuple->GetValue(schema, i);
      if (target_tuple == nullptr || !value.CompareExactlyEquals(target_tuple->GetValue(schema, i))) {
        
        log.modified_fields_[i] = true;
        columns.push_back(schema->GetColumn(i));
        values.push_back(value);
      }
    }
  }
  
  Schema partial(columns);
  
  log.tuple_ = Tuple(values, &partial);
  return log;
}

/**
 * @brief Generate the updated undo log to replace the old one, whereas the tuple is already modified by this txn once.
 *
 * @param schema The schema of the table.
 * @param base_tuple The base tuple before the update, the one retrieved from the table heap. nullptr if the tuple is
 * deleted.
 * @param target_tuple The target tuple after the update. nullptr if this is a deletion.
 * @param log The original undo log.
 * @return The updated undo log.
 */
auto GenerateUpdatedUndoLog(const Schema *schema, const Tuple *base_tuple, const Tuple *target_tuple,
                            const UndoLog &log) -> UndoLog {
  if (log.is_deleted_) {
    return log;
  }
  
  auto original = ReconstructTuple(schema, base_tuple == nullptr ? log.tuple_ : *base_tuple, {0, base_tuple == nullptr}, {log});
  auto updated = GenerateNewUndoLog(schema, &*original, target_tuple, log.ts_, log.prev_version_);
  
  std::vector<Column> columns;
  std::vector<Value> values;
  
  for (uint32_t i = 0; i < schema->GetColumnCount(); i++) {
    updated.modified_fields_[i] = updated.modified_fields_[i] || log.modified_fields_[i];
    
    if (updated.modified_fields_[i]) {
      columns.push_back(schema->GetColumn(i));
      values.push_back(original->GetValue(schema, i));
    }
  }
  
  Schema partial(columns);
  updated.tuple_ = Tuple(values, &partial);
  return updated;
}

auto ModifyTuple(TransactionManager *txn_mgr, TableInfo *table, Transaction *txn, RID rid, const Tuple *target, bool insert)
    -> bool {

  auto guard = table->table_->AcquireTablePageWriteLock(rid);
  auto *page = guard.AsMut<TablePage>();
  auto [meta, tuple] = table->table_->GetTupleWithLockAcquired(rid, page);

  if (meta.ts_ != txn->GetTransactionTempTs() && meta.ts_ > txn->GetReadTs()) {
    txn->SetTainted();
    throw ExecutionException("write conflict");
  }

  if (insert && !meta.is_deleted_) {
    txn->SetTainted();
    throw ExecutionException("duplicate primary key");
  }

  if (!insert && meta.is_deleted_) {
    return false;
  }

  const Tuple *base = meta.is_deleted_ ? nullptr : &tuple;
  auto link = txn_mgr->GetUndoLink(rid);
  
  if (meta.ts_ == txn->GetTransactionTempTs()) {
    if (link.has_value() && link->prev_txn_ == txn->GetTransactionId()) {
      auto log = txn->GetUndoLog(link->prev_log_idx_);
      txn->ModifyUndoLog(link->prev_log_idx_, GenerateUpdatedUndoLog(&table->schema_, base, target, log));
    }
  } else {
    auto log = GenerateNewUndoLog(&table->schema_, base, target, meta.ts_, link.value_or(UndoLink{}));
    link = txn->AppendUndoLog(std::move(log));
    txn_mgr->UpdateUndoLink(rid, link);
  }
  table->table_->UpdateTupleInPlaceWithLockAcquired({txn->GetTransactionTempTs(), target == nullptr}, target == nullptr ? tuple : *target, rid, page);
  txn->AppendWriteSet(table->oid_, rid);
  return true;
}

auto InsertTuple(TransactionManager *txn_mgr, TableInfo *table, IndexInfo *index, Transaction *txn, const Tuple &tuple)
    -> bool {
  Tuple key;
  if (index != nullptr) {
    key = tuple.KeyFromTuple(table->schema_, index->key_schema_, index->index_->GetKeyAttrs());
    std::vector<RID> matches;
    
    index->index_->ScanKey(key, &matches, txn);
    if (!matches.empty()) {
      return ModifyTuple(txn_mgr, table, txn, matches.front(), &tuple, true);
    }
  }

  auto rid = table->table_->InsertTuple({txn->GetTransactionTempTs(), false}, tuple, nullptr, txn, table->oid_);
  if (!rid.has_value()) {
    return false;
  }

  txn->AppendWriteSet(table->oid_, *rid);
  if (index != nullptr && !index->index_->InsertEntry(key, *rid, txn)) {
    txn->SetTainted();

    throw ExecutionException("duplicate primary key");
  }
  return true;
}

void TxnMgrDbg(const std::string &info, TransactionManager *txn_mgr, const TableInfo *table_info,
               TableHeap *table_heap) {
  // always use stderr for printing logs...

  fmt::println(stderr, "{}", info);
  for (auto it = table_heap->MakeIterator(); !it.IsEnd(); ++it) {
    auto rid = it.GetRID();
    auto [meta, tuple, link] = GetTupleAndUndoLink(txn_mgr, table_heap, rid);
    fmt::println(stderr, "{} ts={} deleted={} {}", rid.ToString(), meta.ts_, meta.is_deleted_,
                 tuple.ToString(&table_info->schema_));
    while (link.has_value() && link->IsValid()) {
      auto log = txn_mgr->GetUndoLogOptional(*link);
      if (!log.has_value()) {
        break;
      }
      fmt::println(stderr, "  txn={} log={} ts={} deleted={}", link->prev_txn_, link->prev_log_idx_, log->ts_,
                   log->is_deleted_);
      link = log->prev_version_;
    }
  }

  // We recommend implementing this function as traversing the table heap and print the version chain. An example output
  // of our reference solution:
  //
  // debug_hook: before verify scan
  // RID=0/0 ts=txn8 tuple=(1, <NULL>, <NULL>)
  //   txn8@0 (2, _, _) ts=1
  // RID=0/1 ts=3 tuple=(3, <NULL>, <NULL>)
  //   txn5@0 <del> ts=2
  //   txn3@0 (4, <NULL>, <NULL>) ts=1
  // RID=0/2 ts=4 <del marker> tuple=(<NULL>, <NULL>, <NULL>)
  //   txn7@0 (5, <NULL>, <NULL>) ts=3
  // RID=0/3 ts=txn6 <del marker> tuple=(<NULL>, <NULL>, <NULL>)
  //   txn6@0 (6, <NULL>, <NULL>) ts=2
  //   txn3@1 (7, _, _) ts=1
}

}  // namespace bustub
