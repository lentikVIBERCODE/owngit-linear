#include "repository.hpp"
#include <cstdlib>
#include <gtest/gtest.h>

struct Repo : testing::Test
{
    fs::path old = fs::current_path();
    void SetUp() override
    {
        char pattern[] = "/tmp/owngit-test-XXXXXX";
        ASSERT_NE(mkdtemp(pattern), nullptr);
        fs::current_path(pattern);
        fs::create_directory(ROOT);
    }
    void TearDown() override
    {
        auto dir = fs::current_path();
        fs::current_path(old);
        if (dir != old) {
            fs::remove_all(dir);
        }
    }
};
TEST_F(Repo, LinearRestore)
{
    std::ofstream("a") << "one";
    commit(0, "first");
    std::ofstream("a") << "two";
    ASSERT_TRUE(std::ofstream("b").is_open());
    commit(1, "second");
    checkout(2, "1");
    EXPECT_FALSE(fs::exists("b"));
    EXPECT_EQ(files(".").at("a"), "one");
    commit(2, "restore");
    auto list = history();
    ASSERT_EQ(list.size(), 3U);
    EXPECT_EQ(list[0].parent, 2);
    EXPECT_EQ(list[1].parent, 1);
}
TEST_F(Repo, Dirty)
{
    std::ofstream("a") << "a";
    commit(0, "first");
    std::ofstream("a") << "b";
    EXPECT_THROW(checkout(1, "1"), std::runtime_error);
    EXPECT_EQ(files(".").at("a"), "b");
}
TEST_F(Repo, InvalidCommit)
{
    EXPECT_THROW(commit(0, "empty"), std::runtime_error);
    ASSERT_TRUE(std::ofstream("a").is_open());
    EXPECT_THROW(commit(0, " "), std::runtime_error);
    EXPECT_TRUE(history().empty());
}
TEST_F(Repo, Formats)
{
    History list{{2, 1, "42", "a b"}, {1, 0, "41", "start"}};
    TextFile().save("text", list);
    BinaryFile().save("bin", list);
    EXPECT_EQ(TextFile().load("text"), list);
    EXPECT_EQ(BinaryFile().load("bin"), list);
    fs::resize_file("bin", sizeof(int) - 1);
    EXPECT_THROW((void)BinaryFile().load("bin"), std::runtime_error);
}
TEST_F(Repo, RejectBranch)
{
    std::ofstream("bad") << "3 1 date message\n1 0 date start\n";
    EXPECT_THROW((void)TextFile().load("bad"), std::runtime_error);
}
TEST(Stack, Order)
{
    Stack<int> s;
    s.push(1);
    s.push(2);
    EXPECT_TRUE(s.contains(1));
    EXPECT_EQ(s.pop(), 2);
    EXPECT_EQ(s.pop(), 1);
    EXPECT_THROW(s.pop(), std::out_of_range);
}
