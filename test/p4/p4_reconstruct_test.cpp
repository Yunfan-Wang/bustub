#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Reconstruct, revive) {
  auto schema = ParseCreateStatement("a integer,b double");
  Tuple old({Int(2), DoubleNull()}, schema.get());
  Tuple current({Int(7), Double(3)}, schema.get());
  auto restore = GenerateNewUndoLog(schema.get(), &old, nullptr, 1, {});
  auto remove = GenerateNewUndoLog(schema.get(), nullptr, &current, 2, {});
  EXPECT_FALSE(ReconstructTuple(schema.get(), current, {3, false}, {remove}).has_value());
  auto result = ReconstructTuple(schema.get(), current, {3, false}, {remove, restore});
  ASSERT_TRUE(result.has_value());
  VerifyTuple(schema.get(), *result, {Int(2), DoubleNull()});
}

}  // namespace bustub
