#include <gtest/gtest.h>
#include <algorithm>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "avl.hpp"
#include "allocator.hpp"

template <class Tree>
std::vector<typename Tree::key_type> keys(const Tree &tree)
{
    std::vector<typename Tree::key_type> result;
    for (const auto &item : tree)
        result.push_back(item.first);
    return result;
}

template <class Tree>
std::vector<typename Tree::key_type> reverse_keys(const Tree &tree)
{
    std::vector<typename Tree::key_type> result;
    for (auto it = tree.rbegin(); it != tree.rend(); ++it)
        result.push_back(it->first);
    return result;
}

void check_with_map(const my::avl<int, int> &tree, const std::map<int, int> &expected)
{
    ASSERT_EQ(tree.size(), expected.size());
    ASSERT_TRUE(tree.check_avl());

    auto it = tree.begin();
    for (const auto &item : expected)
    {
        ASSERT_NE(it, tree.end());
        EXPECT_EQ(it->first, item.first);
        EXPECT_EQ(it->second, item.second);
        ++it;
    }
    EXPECT_EQ(it, tree.end());
}

typedef my::avl<int, int> IntTree;
static_assert(std::is_same<std::iterator_traits<IntTree::iterator>::iterator_category,
                           std::bidirectional_iterator_tag>::value);
static_assert(std::is_same<decltype(*std::declval<IntTree::const_iterator>()),
                           const IntTree::value_type &>::value);

TEST(Avl, Empty)
{
    my::avl<int, std::string> tree;
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_EQ(tree.begin(), tree.end());
    EXPECT_EQ(tree.rbegin(), tree.rend());
    EXPECT_EQ(tree.find(10), tree.end());
    EXPECT_FALSE(tree.contains(10));
    EXPECT_EQ(tree.erase(10), 0u);
    EXPECT_EQ(tree.height(), 0);
    EXPECT_TRUE(tree.check_avl());

    tree.clear();
    EXPECT_TRUE(tree.empty());
}

TEST(Avl, SubscriptAndAt)
{
    my::avl<int, std::string> tree;
    tree[2] = "two";
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_EQ(tree.at(2), "two");

    tree[2] = "TWO";
    EXPECT_EQ(tree.size(), 1u);
    EXPECT_EQ(tree[2], "TWO");

    EXPECT_EQ(tree[5], "");
    tree.at(5) = "five";
    const auto &const_tree = tree;
    EXPECT_EQ(const_tree.at(5), "five");
    EXPECT_THROW(tree.at(100), std::out_of_range);
    EXPECT_THROW(const_tree.at(-1), std::out_of_range);
    EXPECT_TRUE(tree.check_avl());
}

TEST(Avl, InsertAndDuplicates)
{
    my::avl<int, std::string> tree;
    auto first = tree.insert({4, "four"});
    ASSERT_TRUE(first.second);
    EXPECT_EQ(first.first->first, 4);

    auto duplicate = tree.insert({4, "not four"});
    EXPECT_FALSE(duplicate.second);
    EXPECT_EQ(duplicate.first, first.first);
    EXPECT_EQ(tree.at(4), "four");
    EXPECT_EQ(tree.size(), 1u);

    std::pair<const int, std::string> value(2, "two");
    auto second = tree.insert(value);
    EXPECT_TRUE(second.second);
    EXPECT_EQ(second.first->second, "two");

    std::pair<int, std::string> movable(8, "eight");
    tree.insert(std::move(movable));
    EXPECT_EQ(tree.at(8), "eight");
    EXPECT_EQ(tree.find(100), tree.end());
    EXPECT_TRUE(tree.contains(2));
    EXPECT_TRUE(tree.check_avl());
}

TEST(Avl, AllFourRotations)
{
    std::vector<std::vector<int>> orders = {
        {30, 20, 10}, // правый поворот
        {10, 20, 30}, // левый
        {30, 10, 20}, // левый + правый
        {10, 30, 20}  // правый + левый
    };

    for (const auto &order : orders)
    {
        IntTree tree;
        for (int key : order)
            tree.insert({key, key * 10});

        EXPECT_EQ(tree.height(), 2);
        EXPECT_TRUE(tree.check_avl());
        EXPECT_EQ(keys(tree), (std::vector<int>{10, 20, 30}));
        EXPECT_EQ(tree.at(20), 200);
    }
}

TEST(Avl, Iterators)
{
    IntTree tree{{5, 50}, {1, 10}, {9, 90}, {3, 30}, {7, 70}};
    EXPECT_EQ(keys(tree), (std::vector<int>{1, 3, 5, 7, 9}));
    EXPECT_EQ(reverse_keys(tree), (std::vector<int>{9, 7, 5, 3, 1}));
    EXPECT_EQ(std::distance(tree.begin(), tree.end()), 5);

    auto it = tree.begin();
    auto old = it++;
    EXPECT_EQ(old->first, 1);
    EXPECT_EQ(it->first, 3);
    ++it;
    EXPECT_EQ(it->first, 5);
    it--;
    EXPECT_EQ(it->first, 3);

    auto last = tree.end();
    --last;
    EXPECT_EQ(last->first, 9);
    EXPECT_EQ(std::prev(tree.end())->first, 9);
    EXPECT_EQ(std::next(tree.begin(), 2)->first, 5);

    auto found = std::find_if(tree.begin(), tree.end(),
                              [](const IntTree::value_type &item) {
                                  return item.second == 70;
                              });
    ASSERT_NE(found, tree.end());
    EXPECT_EQ(found->first, 7);

    tree.begin()->second = 15;
    EXPECT_EQ(tree.at(1), 15);
    const IntTree &const_tree = tree;
    IntTree::const_iterator const_it = tree.begin();
    EXPECT_EQ(const_it, const_tree.cbegin());
    EXPECT_EQ(const_it->second, 15);
    EXPECT_EQ(reverse_keys(const_tree), (std::vector<int>{9, 7, 5, 3, 1}));
}

TEST(Avl, EraseLeafOneChildAndTwoChildren)
{
    IntTree tree{{50, 1}, {30, 2}, {70, 3}, {20, 4}, {40, 5},
                 {60, 6}, {80, 7}, {35, 8}, {45, 9}, {65, 10}};
    std::map<int, int> expected;
    for (const auto &item : tree)
        expected.insert(item);

    auto remove = [&](int key) {
        EXPECT_EQ(tree.erase(key), 1u);
        expected.erase(key);
        check_with_map(tree, expected);
    };

    remove(20); // лист
    remove(40); // два ребёнка, следующий узел не является прямым ребёнком
    remove(60); // один ребёнок
    remove(50); // корень с двумя детьми
    remove(80); // ещё один лист, теперь уже после поворотов

    EXPECT_EQ(tree.erase(12345), 0u);
    check_with_map(tree, expected);

    for (int key : {30, 35, 45, 65, 70})
        remove(key);
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.begin(), tree.end());
}

TEST(Avl, EraseByIterator)
{
    IntTree tree;
    for (int i = 1; i <= 7; i++)
        tree.insert({i, i});

    auto next = tree.erase(tree.find(4));
    ASSERT_NE(next, tree.end());
    EXPECT_EQ(next->first, 5);
    EXPECT_FALSE(tree.contains(4));
    EXPECT_TRUE(tree.check_avl());

    next = tree.erase(tree.begin());
    EXPECT_EQ(next->first, 2);
    auto last = tree.end();
    --last;
    EXPECT_EQ(tree.erase(last), tree.end());
    EXPECT_EQ(keys(tree), (std::vector<int>{2, 3, 5, 6}));

    // const_iterator тоже должен приниматься
    IntTree::const_iterator const_pos = tree.find(3);
    tree.erase(const_pos);
    EXPECT_FALSE(tree.contains(3));

    while (!tree.empty())
        tree.erase(tree.begin());
    EXPECT_EQ(tree.size(), 0u);
    EXPECT_TRUE(tree.check_avl());
}

TEST(Avl, ClearAndUseAgain)
{
    IntTree tree;
    for (int i = 0; i < 100; i++)
        tree.insert({i, i + 1});
    ASSERT_EQ(tree.size(), 100u);

    tree.clear();
    EXPECT_TRUE(tree.empty());
    EXPECT_EQ(tree.height(), 0);
    EXPECT_EQ(tree.begin(), tree.end());

    tree[10] = 100;
    tree[5] = 50;
    EXPECT_EQ(tree.size(), 2u);
    EXPECT_EQ(keys(tree), (std::vector<int>{5, 10}));
    EXPECT_TRUE(tree.check_avl());
}

TEST(Avl, ManyRandomInsertAndErase)
{
    const int count = 300;
    std::vector<int> order(count);
    std::iota(order.begin(), order.end(), 0);
    std::mt19937 random(42);

    IntTree tree;
    std::map<int, int> expected;
    std::shuffle(order.begin(), order.end(), random);
    for (int key : order)
    {
        auto result = tree.insert({key, key % 17});
        EXPECT_TRUE(result.second);
        expected[key] = key % 17;
        check_with_map(tree, expected);
    }

    EXPECT_EQ(tree.size(), static_cast<std::size_t>(count));
    EXPECT_LE(tree.height(), 20);
    std::shuffle(order.begin(), order.end(), random);
    for (int key : order)
    {
        EXPECT_EQ(tree.erase(key), 1u);
        expected.erase(key);
        check_with_map(tree, expected);
    }
    EXPECT_TRUE(tree.empty());
}

TEST(Avl, SortedInsertDoesNotMakeLongChain)
{
    IntTree tree;
    for (int i = 0; i < 1000; i++)
        tree.insert({i, i});
    EXPECT_TRUE(tree.check_avl());
    EXPECT_LE(tree.height(), 15);
    EXPECT_EQ(tree.begin()->first, 0);
    EXPECT_EQ(std::prev(tree.end())->first, 999);

    for (int i = 0; i < 1000; i += 2)
        EXPECT_EQ(tree.erase(i), 1u);
    EXPECT_EQ(tree.size(), 500u);
    EXPECT_TRUE(tree.check_avl());
    for (int i = 0; i < 1000; i++)
        EXPECT_EQ(tree.contains(i), i % 2 == 1);
}

TEST(Avl, CustomCompare)
{
    my::avl<int, int, std::greater<int>> tree{{1, 10}, {5, 50}, {3, 30}};
    EXPECT_EQ(keys(tree), (std::vector<int>{5, 3, 1}));
    EXPECT_EQ(reverse_keys(tree), (std::vector<int>{1, 3, 5}));
    EXPECT_TRUE(tree.check_avl());
    EXPECT_EQ(tree.at(3), 30);
    EXPECT_TRUE(tree.contains(5));
    EXPECT_FALSE(tree.contains(4));

    tree.erase(5);
    EXPECT_EQ(keys(tree), (std::vector<int>{3, 1}));
    EXPECT_TRUE(tree.check_avl());
}

TEST(Avl, CopyAndMove)
{
    IntTree original{{1, 10}, {2, 20}, {3, 30}};
    IntTree copy(original);
    EXPECT_EQ(keys(copy), keys(original));
    EXPECT_TRUE(copy.check_avl());

    copy[1] = 100;
    copy[4] = 40;
    EXPECT_EQ(original.at(1), 10);
    EXPECT_FALSE(original.contains(4));

    IntTree assigned;
    assigned = original;
    EXPECT_EQ(keys(assigned), keys(original));
    EXPECT_EQ(assigned.size(), 3u);

    IntTree moved(std::move(copy));
    EXPECT_TRUE(copy.empty());
    EXPECT_EQ(moved.at(1), 100);
    EXPECT_TRUE(moved.check_avl());

    copy[99] = 990; // перемещённым объектом можно снова пользоваться
    EXPECT_EQ(copy.size(), 1u);
    EXPECT_TRUE(copy.check_avl());

    IntTree move_assigned;
    move_assigned.insert({1000, 1});
    move_assigned = std::move(moved);
    EXPECT_TRUE(moved.empty());
    EXPECT_FALSE(move_assigned.contains(1000));
    EXPECT_EQ(move_assigned.at(4), 40);
    EXPECT_TRUE(move_assigned.check_avl());
}

TEST(Avl, OwnAllocator)
{
    typedef my::allocator<std::pair<const int, std::string>> Alloc;
    typedef my::avl<int, std::string, std::less<int>, Alloc> Tree;

    ASSERT_EQ(my::allocated_blocks(), 0u);
    {
        Tree tree;
        for (int i = 0; i < 50; i++)
            tree.insert({i, std::to_string(i)});

        EXPECT_EQ(my::allocated_blocks(), tree.size());
        EXPECT_EQ(tree.at(25), "25");
        EXPECT_TRUE(tree.check_avl());

        Tree copy(tree);
        EXPECT_EQ(my::allocated_blocks(), tree.size() + copy.size());
        copy.clear();
        EXPECT_EQ(my::allocated_blocks(), tree.size());

        for (int i = 0; i < 50; i += 2)
            tree.erase(i);
        EXPECT_EQ(my::allocated_blocks(), tree.size());
        tree.clear();
        EXPECT_EQ(my::allocated_blocks(), 0u);

        tree.insert({1, "again"});
        EXPECT_EQ(my::allocated_blocks(), 1u);
    }
    EXPECT_EQ(my::allocated_blocks(), 0u);
}

TEST(Avl, MoveOnlyMappedType)
{
    typedef my::avl<int, std::unique_ptr<int>> Tree;
    Tree tree;
    tree.insert(Tree::value_type(1, std::make_unique<int>(10)));
    tree.insert(Tree::value_type(2, std::make_unique<int>(20)));
    tree[3] = std::make_unique<int>(30);

    ASSERT_EQ(tree.size(), 3u);
    EXPECT_EQ(*tree.at(1), 10);
    EXPECT_EQ(*tree.find(2)->second, 20);
    EXPECT_EQ(*tree.at(3), 30);
    tree.erase(2);
    EXPECT_FALSE(tree.contains(2));
    EXPECT_TRUE(tree.check_avl());
}

TEST(Avl, StringKeys)
{
    my::avl<std::string, int> tree;
    std::string key = "abcde";
    tree[std::move(key)] = 5;
    tree["abc"] = 3;
    tree["abcdef"] = 6;

    EXPECT_EQ(tree.at("abcde"), 5);
    EXPECT_EQ(tree.begin()->first, "abc");
    EXPECT_EQ(std::prev(tree.end())->first, "abcdef");
    EXPECT_TRUE(tree.check_avl());
}

