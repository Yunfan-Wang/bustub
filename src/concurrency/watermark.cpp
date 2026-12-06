//===----------------------------------------------------------------------===//
//
//                         BusTub
//
// watermark.cpp
//
// Identification: src/concurrency/watermark.cpp
//
// Copyright (c) 2015-2025, Carnegie Mellon University Database Group
//
//===----------------------------------------------------------------------===//

#include "concurrency/watermark.h"
#include <exception>
#include "common/exception.h"

namespace bustub {

auto Watermark::AddTxn(timestamp_t read_ts) -> void {
  if (read_ts < commit_ts_) {
    throw Exception("read ts < commit ts");
  }

  // TODO(P4): implement me!
  current_reads_[read_ts]++;
  timestamps_.insert(read_ts);
  watermark_ = *timestamps_.begin();

}

auto Watermark::RemoveTxn(timestamp_t read_ts) -> void {
  // TODO(P4): implement me!
  auto it = current_reads_.find(read_ts);
  if (it == current_reads_.end()) {
    return;
  }
  it->second--;
  
  if (it->second == 0) {
    current_reads_.erase(it);
    timestamps_.erase(read_ts);
  }
  watermark_ = timestamps_.empty() ? commit_ts_ : *timestamps_.begin();

}

}  // namespace bustub
