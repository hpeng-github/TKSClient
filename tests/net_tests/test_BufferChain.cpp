/**
 *  test_BufferChain.cpp — unit tests for BufferChain
 */
#include <gtest/gtest.h>
#include "BufferChain.h"

using namespace tkn;

TEST(BufferChain, Empty) {
    BufferChain chain;
    EXPECT_TRUE(chain.empty());
    EXPECT_EQ(chain.size(), 0u);
}

TEST(BufferChain, AppendAndSize) {
    BufferChain chain;
    std::byte data[] = {std::byte{1}, std::byte{2}, std::byte{3}};

    chain.appendCopy(ByteSpan(data, 3));
    EXPECT_FALSE(chain.empty());
    EXPECT_EQ(chain.size(), 3u);
}

TEST(BufferChain, ContiguousSingleSegment) {
    BufferChain chain;
    std::byte data[] = {std::byte{10}, std::byte{20}, std::byte{30}};
    chain.appendCopy(ByteSpan(data, 3));

    std::optional<ByteSpan> contig = chain.contiguous();
    ASSERT_TRUE(contig.has_value());
    EXPECT_EQ(contig->size(), 3u);
    EXPECT_EQ((*contig)[0], std::byte{10});
    EXPECT_EQ((*contig)[1], std::byte{20});
    EXPECT_EQ((*contig)[2], std::byte{30});
}

TEST(BufferChain, FlattenMultiSegment) {
    BufferChain chain;
    std::byte d1[] = {std::byte{1}, std::byte{2}};
    std::byte d2[] = {std::byte{3}, std::byte{4}, std::byte{5}};

    chain.appendCopy(ByteSpan(d1, 2));
    chain.appendCopy(ByteSpan(d2, 3));

    EXPECT_EQ(chain.size(), 5u);

    ByteVec flat = chain.flatten();
    EXPECT_EQ(flat.size(), 5u);
    EXPECT_EQ(flat[0], std::byte{1});
    EXPECT_EQ(flat[4], std::byte{5});
}

TEST(BufferChain, Consume) {
    BufferChain chain;
    std::byte data[] = {std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}};
    chain.appendCopy(ByteSpan(data, 5));

    chain.consume(2);
    EXPECT_EQ(chain.size(), 3u);

    ByteVec flat = chain.flatten();
    EXPECT_EQ(flat[0], std::byte{3});
    EXPECT_EQ(flat[2], std::byte{5});
}

TEST(BufferChain, ConsumeAll) {
    BufferChain chain;
    std::byte data[] = {std::byte{1}, std::byte{2}};
    chain.appendCopy(ByteSpan(data, 2));

    chain.consume(2);
    EXPECT_TRUE(chain.empty());
    EXPECT_EQ(chain.size(), 0u);
}

TEST(BufferChain, Clear) {
    BufferChain chain;
    std::byte data[] = {std::byte{1}};
    chain.appendCopy(ByteSpan(data, 1));

    chain.clear();
    EXPECT_TRUE(chain.empty());
    EXPECT_EQ(chain.size(), 0u);
}
