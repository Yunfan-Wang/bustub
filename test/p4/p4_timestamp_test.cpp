#include "common/bustub_instance.h"
#include "concurrency/transaction_manager.h"
#include "gtest/gtest.h"

namespace bustub {

TEST(P4Timestamp, shared) {
  BusTubInstance db;
  auto *manager = db.txn_manager_.get();
  auto *a = manager->Begin();
  auto *b = manager->Begin();
  auto *c = manager->Begin();
  EXPECT_EQ(0, a->GetReadTs());
  EXPECT_TRUE(manager->Commit(c));
  EXPECT_EQ(1, c->GetCommitTs());
  EXPECT_EQ(0, manager->GetWatermark());
  manager->Abort(a);
  EXPECT_EQ(0, manager->GetWatermark());
  manager->Abort(b);
  EXPECT_EQ(1, manager->GetWatermark());
  auto *d = manager->Begin();
  EXPECT_EQ(1, d->GetReadTs());
  EXPECT_TRUE(manager->Commit(d));
  EXPECT_EQ(2, manager->GetWatermark());
}

}  // namespace bustub
