#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Undo, revert) {
  auto schema = ParseCreateStatement("a integer,b integer");
  Tuple before({Int(1), IntNull()}, schema.get());
  Tuple middle({Int(2), Int(3)}, schema.get());
  auto log = GenerateNewUndoLog(schema.get(), &before, &middle, 4, {});
  auto merged = GenerateUpdatedUndoLog(schema.get(), &middle, &before, log);
  EXPECT_EQ(4, merged.ts_);
  EXPECT_TRUE(merged.modified_fields_[0]);
  EXPECT_TRUE(merged.modified_fields_[1]);
  auto restored = ReconstructTuple(schema.get(), before, {9, false}, {merged});
  ASSERT_TRUE(restored.has_value());
  VerifyTuple(schema.get(), *restored, {Int(1), IntNull()});
}

}  // namespace bustub
