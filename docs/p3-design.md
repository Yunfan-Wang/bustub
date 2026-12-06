# Project 3 Design Document

<!--
A draft outline for your Project 3 Design Document. You should aim to provide an intuitive explanation of your thought process. It should be about 200-500 words. >
-->

**Name:** Yunfan Wang

**Andrew ID / Email:** yunfanw2/yunfanw2@andrew.cmu.edu

## IntermediateResultPage

I implemented a slotted page. In header, we store the tuple count and the tail of the free space. In each slot, we store the offset and the length of 1 tuple. Slots will grow forward. The tuple bytes are serialized and grow backwards. This will pack varying length tuples yet without the need to reserve same space for every row. For each append, it does the precheck on whether the new slot and payload would fit before doing write operation on either. For complexity analysis, locating a slot by index takes constant time. And appending or reconstructing operations take a time proportional to its byte length, and each tuple will add two 32b fileds of overhead.


## Pipeline breakers
In this implementation, Aggregation, HashJoin, ExternalMergeSort, TopN, and WindowFunction are pipeline breakers in this implementation. Check the code, and you would find their individual Init() methods consume input before the executor can emit its first result. Functions:
Aggregation builds groups, and hash join partitions both inputs, sort merge runs, TopN fills the bounded heap and sort it, windo execution computes the results for its partitions. Function Next() resumes from saved state and it returns up to 1 batch. 
It is worth noting that Hash Join function also builds the current right-side chunk as needed in function Next(). Limit can forward rows from its child as they arrive.

## External Mergesort

I sort tuples that can fit on one intermediate page to form a initial run. For each merge run, the executor first reads two runs with buffer pool read guards obtained, then it writes a new run with write guards obtained. Each run owns its own page IDs. After a pair has done merging, the older runs will release their hold on pages through the function DeletePage(). The final run is then released once its output is consumed. It will also be released in special occasssion that the executor is destroyed if a parent would stop early.

I implemented the policy that would merge two runs at a time. For a kway merge, I keep 1 cursor per input run and would put each current tuple in a min heap (pq with greater as comparator for standard cpp explanation.) Each pop action emits the smallest tuple and advances only the cursor towards that run. 

## Leaderboard Optimizations

I did not add do leaderboard optimization.

## AI Usage

I used AI to write local test files and clarify design ideas and discuss why some local test might fail. I deliver design ideas to actual codes by hands.

## AI Reflection

Project 3 AI Interaction
Design and Implementation Discussions
1. IntermediateResultPage::Append()
Initially, I was considering allocating the same amount of space for every tuple. I used AI to understand how variable-length tuples could be stored more efficiently. After the discussion, I decided to store the actual tuple bytes and maintain the offset and length of each tuple in a slot.

2. ScanTree()
Initially, I was confused about where to start scanning a composite index. My original idea was to scan from the beginning of the index and check each key. Through discussing with AI, I understood that I could directly start from the first possible matching key and stop when the prefix changed. This helped me avoid unnecessary index traversal.

3. Optimizer::OptimizeSeqScanAsIndexScan()
I was initially considering traversing the predicate separately for AND and OR expressions. I discussed this approach with AI and realized that I could identify the logical operator first and collect the relevant conditions through a single traversal. This simplified my predicate analysis.

4. HashJoinExecutor::BuildChunk()
My initial approach was to build a hash table containing the entire right input. However, I was uncertain about how to handle large inputs under the memory constraint. I used AI to explore partitioning and chunk-based processing. I then implemented a design that builds the hash table one chunk at a time.

5. ExternalMergeSortExecutor::Init()
Initially, I wanted to collect all tuples into a vector and sort them directly. I discussed the memory limitation with AI and understood why this approach would not work for large inputs.

6. TopNExecutor::Init()
I was considering reusing the regular sort approach for TopN. After discussing the difference between sorting and selecting the best N tuples with AI, I realized that maintaining a heap of size N would be more efficient. I used this idea to reduce the number of tuples stored and sorted during execution.

7. WindowFunctionExecutor::Init()
Initially, I was unsure how to combine the results of multiple window functions when they had different sorting orders. I used AI to figure out how to maintain the relationship between window results and their original tuples. I then kept track of the original tuple positions and stored the calculated results accordingly.

Debugging and Implementation Refinements
1. IntermediateResultPage::Append()
During testing, I was confused about why a tuple could not be inserted even when its size appeared to fit in the remaining space. After discussing this with AI, I realized that I also needed to account for the slot metadata. I adjusted the space check to include both the tuple and its slot before modifying the page.

2. ScanTree()
While implementing the index scan, I encountered a Clang compilation error related to iterator assignment. I used AI to investigate the cause and found that the assignment involved an implicit copy assignment of the comparator.

3. Optimizer::OptimizeSeqScanAsIndexScan()
I was initially unsure whether an index on column a could be used for a predicate such as a = 1 OR b = 2. Through discussing this example with AI, I realized that tuples satisfying only the second condition would be missed.

4. AggregationExecutor::Init()
I encountered an edge case where aggregation returned no tuples when the input was empty. I used AI to understand why COUNT(*) should still return a result without GROUP BY. I then handled the empty input by inserting an initial aggregation group when necessary.

5. NestedLoopJoinExecutor::Next()
During the implementation of batch-based execution, I was confused about when the right child should be initialized again. I discussed this with AI and understood that restarting the right child is necessary when moving to a new left tuple, but not when an output batch becomes full. This helped me manage the executor's state across multiple Next() calls.

6. HashJoinExecutor::BuildChunk()
While implementing LEFT JOIN with chunk-based hash tables, I was initially considering returning a NULL-extended tuple whenever a left tuple had no match in the current chunk. After discussing this with AI, I realized that the tuple could still match in a later chunk. I adjusted my implementation to track whether each left tuple had matched across all chunks.

7. HashJoinExecutor::PartitionInput()
My hash join produced correct results but failed the disk-write performance test. I used AI to investigate why the implementation generated excessive disk writes. I realized that maintaining 16 partitions with only eight buffer pool frames could cause frequent page eviction. Based on this observation, I reduced the partition count to four to address the issue.

8. MergeSortRun::~MergeSortRun()
Initially, I was unclear about whether dropping a page guard would also delete its temporary page. I discussed the page lifecycle with AI and understood the difference between releasing a page guard and deleting a page. I then made the merge sort run responsible for deleting the temporary pages it owned.

9. LimitExecutor::Next()
I was unsure how to handle cases where the remaining limit was smaller than the requested batch size. Through discussing this with AI, I realized that I could request only the remaining number of tuples from the child executor. I also used the actual number of returned tuples to update the remaining limit.

10. TopNExecutor::Init()
While implementing the heap, I was confused about the direction of the comparator. I used AI to understand why the worst retained tuple should be placed at the root. This allowed me to easily compare each incoming tuple against the current worst candidate and replace it when necessary.

11. WindowFunctionExecutor::Init()
I was initially confused about how RANK() handles tuples with equal ordering values, especially when ranks contain gaps such as 1, 1, 3. I discussed the ranking behavior with AI and understood that tied tuples share the position of the first tuple in their group. This also helped me understand how tied groups should be processed when calculating running window aggregates.