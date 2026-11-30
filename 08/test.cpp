#include <gtest/gtest.h>
#include <iostream>
#include <stdexcept>
#include <string>

#include "format.hpp"

// свой тип с оператором вывода
struct Point
{
    int x;
    int y;
};

std::ostream &operator<<(std::ostream &out, const Point &p)
{
    return out << "(" << p.x << ", " << p.y << ")";
}

// тип у которого вывод кидает исключение
struct Bomb
{
};

std::ostream &operator<<(std::ostream &, const Bomb &)
{
    throw std::logic_error("bomb");
}

// считаем сколько раз вывели
struct Counter
{
    static int calls;
};
int Counter::calls = 0;

std::ostream &operator<<(std::ostream &out, const Counter &)
{
    Counter::calls++;
    return out << "c";
}

// у этого типа вывода в поток нет
struct Silent
{
};

// ---------- концепт ----------

static_assert(Printable<int>);
static_assert(Printable<int &>);
static_assert(Printable<const char (&)[4]>);
static_assert(Printable<std::string>);
static_assert(Printable<Point>);
static_assert(!Printable<Silent>);
static_assert(!Printable<Silent &>);

TEST(Concept, Printable)
{
    // основная проверка выше в static_assert, тут чтобы тест был виден в списке
    EXPECT_TRUE(Printable<double>);
    EXPECT_FALSE(Printable<Silent>);
}

// ---------- нормальная работа ----------

TEST(Format, Example)
{
    auto text = format("{1}+{1} = {0}", 2, "one");
    EXPECT_EQ(text, "one+one = 2");
}

TEST(Format, EmptyString)
{
    EXPECT_EQ(format(""), "");
    EXPECT_EQ(format("", 1, 2, 3), "");
}

TEST(Format, NoPlaceholders)
{
    EXPECT_EQ(format("просто текст"), "просто текст");
    EXPECT_EQ(format("hello world", 1), "hello world");
}

TEST(Format, OnlyPlaceholder)
{
    EXPECT_EQ(format("{0}", 42), "42");
    EXPECT_EQ(format("{0}", "abc"), "abc");
}

TEST(Format, PlaceholderAtStartAndEnd)
{
    EXPECT_EQ(format("{0} text", 1), "1 text");
    EXPECT_EQ(format("text {0}", 1), "text 1");
    EXPECT_EQ(format("{0}{1}", 1, 2), "12");
    EXPECT_EQ(format("{1}{0}{1}", 1, 2), "212");
}

TEST(Format, SameArgumentManyTimes)
{
    EXPECT_EQ(format("{0} {0} {0}", "a"), "a a a");
}

TEST(Format, ArgumentsNotInOrder)
{
    EXPECT_EQ(format("{2} {0} {1}", "a", "b", "c"), "c a b");
}

TEST(Format, UnusedArguments)
{
    EXPECT_EQ(format("{1}", 10, 20, 30), "20");
    EXPECT_EQ(format("x", 10, 20, 30), "x");
}

TEST(Format, MultiDigitIndex)
{
    EXPECT_EQ(format("{10}", 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, "ten"), "ten");
    EXPECT_EQ(format("{1}{0}", 'a', 'b'), "ba");
}

TEST(Format, LeadingZeros)
{
    EXPECT_EQ(format("{00}", 5), "5");
    EXPECT_EQ(format("{01}", 5, 6), "6");
}

TEST(Format, DifferentTypes)
{
    EXPECT_EQ(format("{0}", 1), "1");
    EXPECT_EQ(format("{0}", -1), "-1");
    EXPECT_EQ(format("{0}", 1u), "1");
    EXPECT_EQ(format("{0}", 10000000000LL), "10000000000");
    EXPECT_EQ(format("{0}", 2.5), "2.5");
    EXPECT_EQ(format("{0}", 'x'), "x");
    EXPECT_EQ(format("{0}", true), "1");
    EXPECT_EQ(format("{0}", std::string("str")), "str");
    EXPECT_EQ(format("{0}", "literal"), "literal");
}

TEST(Format, ArgumentsOfManyTypesAtOnce)
{
    auto text = format("{0}-{1}-{2}-{3}-{4}", 1, 'c', "s", 1.5, std::string("t"));
    EXPECT_EQ(text, "1-c-s-1.5-t");
}

TEST(Format, EmptyStringArgument)
{
    EXPECT_EQ(format("[{0}]", ""), "[]");
    EXPECT_EQ(format("[{0}]", std::string()), "[]");
}

TEST(Format, CustomType)
{
    Point p{1, 2};
    EXPECT_EQ(format("p = {0}", p), "p = (1, 2)");
    EXPECT_EQ(format("{0} {1}", Point{3, 4}, 5), "(3, 4) 5");
}

TEST(Format, LvalueRvalueAndConst)
{
    std::string s = "abc";
    const std::string cs = "const";
    int n = 7;
    EXPECT_EQ(format("{0} {1} {2} {3}", s, cs, n, std::string("tmp")), "abc const 7 tmp");
}

TEST(Format, ForwardingKeepsValueCategory)
{
    // временные и lvalue оба должны проходить
    std::string s = "lv";
    EXPECT_EQ(format("{0} {1} {2}", s, std::move(s), std::string("tmp")), "lv lv tmp");
    int n = 5;
    int &r = n;
    const int &cr = n;
    EXPECT_EQ(format("{0}{1}{2}", n, r, cr), "555");
}

TEST(Format, ArgumentIsNotChanged)
{
    std::string s = "abc";
    format("{0}{0}", s);
    EXPECT_EQ(s, "abc");
}

TEST(Format, FormatAsStdString)
{
    std::string f = "{0}!";
    EXPECT_EQ(format(f, "hi"), "hi!");
}

TEST(Format, ArgumentWithBracesInside)
{
    // фигурные скобки внутри самого аргумента не должны разбираться
    EXPECT_EQ(format("{0}", "{1}"), "{1}");
    EXPECT_EQ(format("{0} {1}", "{", "}"), "{ }");
    EXPECT_EQ(format("{0}", "{0}"), "{0}");
}

TEST(Format, ArgumentOutputOnceForEachUse)
{
    Counter::calls = 0;
    Counter c;
    // каждый аргумент выводится в поток один раз, сколько бы раз он ни стоял в строке
    format("{0}{0}{0}", c);
    EXPECT_EQ(Counter::calls, 1);
}

TEST(Format, SpecialSymbolsInText)
{
    EXPECT_EQ(format("a\nb\t{0}\n", 1), "a\nb\t1\n");
    EXPECT_EQ(format("100% {0} $ # ( ) [ ]", 1), "100% 1 $ # ( ) [ ]");
}

TEST(Format, LongString)
{
    std::string fmt;
    std::string expected;
    for (int i = 0; i < 1000; i++)
    {
        fmt += "a{0}";
        expected += "ab";
    }
    EXPECT_EQ(format(fmt, "b"), expected);
}

// ---------- ошибки со скобками ----------

TEST(FormatBraces, SingleOpen)
{
    EXPECT_THROW(format("{"), BraceError);
    EXPECT_THROW(format("abc {", 1), BraceError);
    EXPECT_THROW(format("{ abc", 1), BraceError);
}

TEST(FormatBraces, SingleClose)
{
    EXPECT_THROW(format("}"), BraceError);
    EXPECT_THROW(format("abc }", 1), BraceError);
    EXPECT_THROW(format("} abc", 1), BraceError);
}

TEST(FormatBraces, CloseBeforeOpen)
{
    EXPECT_THROW(format("}{", 1), BraceError);
    EXPECT_THROW(format("}0{", 1), BraceError);
}

TEST(FormatBraces, ExtraCloseAfterPlaceholder)
{
    EXPECT_THROW(format("{0}}", 1), BraceError);
    EXPECT_THROW(format("{0} }", 1), BraceError);
}

TEST(FormatBraces, ExtraOpenBeforePlaceholder)
{
    EXPECT_THROW(format("{{0}", 1), BraceError);
    EXPECT_THROW(format("{ {0}", 1), BraceError);
}

TEST(FormatBraces, DoubleBraces)
{
    // экранирования у нас нет, значит это просто ошибка
    EXPECT_THROW(format("{{}}", 1), BraceError);
    EXPECT_THROW(format("{{0}}", 1), BraceError);
    EXPECT_THROW(format("{{", 1), BraceError);
    EXPECT_THROW(format("}}", 1), BraceError);
}

TEST(FormatBraces, Empty)
{
    EXPECT_THROW(format("{}", 1), BraceError);
    EXPECT_THROW(format("{} {}", 1, 2), BraceError);
    EXPECT_THROW(format("{}"), BraceError);
}

TEST(FormatBraces, NotClosed)
{
    EXPECT_THROW(format("{0", 1), BraceError);
    EXPECT_THROW(format("{0 text", 1), BraceError);
    EXPECT_THROW(format("{12", 1), BraceError);
    EXPECT_THROW(format("{0{", 1), BraceError);
}

TEST(FormatBraces, NotNumber)
{
    EXPECT_THROW(format("{a}", 1), BraceError);
    EXPECT_THROW(format("{abc}", 1), BraceError);
    EXPECT_THROW(format("{0a}", 1), BraceError);
    EXPECT_THROW(format("{a0}", 1), BraceError);
    EXPECT_THROW(format("{0.5}", 1), BraceError);
    EXPECT_THROW(format("{0,1}", 1, 2), BraceError);
    EXPECT_THROW(format("{0:d}", 1), BraceError);
}

TEST(FormatBraces, NegativeAndPlus)
{
    EXPECT_THROW(format("{-1}", 1), BraceError);
    EXPECT_THROW(format("{+0}", 1), BraceError);
}

TEST(FormatBraces, Spaces)
{
    EXPECT_THROW(format("{ 0}", 1), BraceError);
    EXPECT_THROW(format("{0 }", 1), BraceError);
    EXPECT_THROW(format("{ 0 }", 1), BraceError);
    EXPECT_THROW(format("{ }", 1), BraceError);
}

TEST(FormatBraces, NestedBraces)
{
    EXPECT_THROW(format("{0{1}}", 1, 2), BraceError);
}

TEST(FormatBraces, ErrorAfterGoodPlaceholders)
{
    EXPECT_THROW(format("{0} {1} {", 1, 2), BraceError);
    EXPECT_THROW(format("{0} {1} }", 1, 2), BraceError);
    EXPECT_THROW(format("{0} {x} {1}", 1, 2), BraceError);
}


TEST(FormatBraces, Position)
{
    try
    {
        format("abc }", 1);
        FAIL() << "должно было быть исключение";
    }
    catch (const BraceError &e)
    {
        EXPECT_EQ(e.pos(), 4u);
    }

    try
    {
        format("ab{0} {x}", 1);
        FAIL() << "должно было быть исключение";
    }
    catch (const BraceError &e)
    {
        EXPECT_EQ(e.pos(), 6u);
    }

    try
    {
        format("{", 1);
        FAIL() << "должно было быть исключение";
    }
    catch (const BraceError &e)
    {
        EXPECT_EQ(e.pos(), 0u);
    }
}

TEST(FormatBraces, Message)
{
    try
    {
        format("}", 1);
        FAIL() << "должно было быть исключение";
    }
    catch (const BraceError &e)
    {
        EXPECT_FALSE(std::string(e.what()).empty());
    }
}

// ---------- ошибки с аргументами ----------

TEST(FormatArguments, NoArguments)
{
    EXPECT_THROW(format("{0}"), ArgumentError);
    EXPECT_THROW(format("text {5} text"), ArgumentError);
}

TEST(FormatArguments, IndexEqualToCount)
{
    // граница: 2 аргумента, значит {1} можно, а {2} уже нет
    EXPECT_NO_THROW(format("{1}", 1, 2));
    EXPECT_THROW(format("{2}", 1, 2), ArgumentError);
    EXPECT_NO_THROW(format("{0}", 1));
    EXPECT_THROW(format("{1}", 1), ArgumentError);
}

TEST(FormatArguments, IndexGreaterThanCount)
{
    EXPECT_THROW(format("{3}", 1, 2), ArgumentError);
    EXPECT_THROW(format("{100}", 1, 2), ArgumentError);
}

TEST(FormatArguments, OneBadAmongGood)
{
    EXPECT_THROW(format("{0} {1} {2}", 1, 2), ArgumentError);
    EXPECT_THROW(format("{0} {0} {5}", 1), ArgumentError);
}

TEST(FormatArguments, HugeIndex)
{
    EXPECT_THROW(format("{99999999999999999999999999}", 1), ArgumentError);
    EXPECT_THROW(format("{18446744073709551616}", 1), ArgumentError);
    EXPECT_THROW(format("{18446744073709551615}", 1), ArgumentError);
}

TEST(FormatArguments, Details)
{
    try
    {
        format("{4}", 1, 2, 3);
        FAIL() << "должно было быть исключение";
    }
    catch (const ArgumentError &e)
    {
        EXPECT_EQ(e.index(), 4u);
        EXPECT_EQ(e.count(), 3u);
        EXPECT_FALSE(std::string(e.what()).empty());
    }

    try
    {
        format("{0}");
        FAIL() << "должно было быть исключение";
    }
    catch (const ArgumentError &e)
    {
        EXPECT_EQ(e.index(), 0u);
        EXPECT_EQ(e.count(), 0u);
    }
}

TEST(FormatArguments, FirstErrorWins)
{
    // сначала по порядку встречается плохой номер, потом плохая скобка
    EXPECT_THROW(format("{5} }", 1), ArgumentError);
    // а тут наоборот
    EXPECT_THROW(format("} {5}", 1), BraceError);
}


// ---------- иерархия исключений ----------

TEST(FormatExceptions, Hierarchy)
{
    EXPECT_THROW(format("{", 1), FormatError);
    EXPECT_THROW(format("{5}", 1), FormatError);
    EXPECT_THROW(format("{", 1), std::runtime_error);
    EXPECT_THROW(format("{5}", 1), std::runtime_error);
    EXPECT_THROW(format("{", 1), std::exception);
}

TEST(FormatExceptions, TypesAreDifferent)
{
    try
    {
        format("{", 1);
        FAIL() << "должно было быть исключение";
    }
    catch (const ArgumentError &)
    {
        FAIL() << "должен быть BraceError";
    }
    catch (const BraceError &)
    {
        SUCCEED();
    }

    try
    {
        format("{3}", 1);
        FAIL() << "должно было быть исключение";
    }
    catch (const BraceError &)
    {
        FAIL() << "должен быть ArgumentError";
    }
    catch (const ArgumentError &)
    {
        SUCCEED();
    }
}

TEST(FormatExceptions, CatchByBase)
{
    int caught = 0;
    const char *bad[] = {"{", "}", "{}", "{a}", "{7}", "{0"};
    for (const char *s : bad)
    {
        try
        {
            format(s, 1);
        }
        catch (const FormatError &)
        {
            caught++;
        }
    }
    EXPECT_EQ(caught, 6);
}

TEST(FormatExceptions, ExceptionFromOutputOperatorGoesOut)
{
    // если у аргумента вывод кидает своё исключение, мы его не прячем
    EXPECT_THROW(format("{0}", Bomb()), std::logic_error);
    EXPECT_THROW(format("{0} {1}", 1, Bomb()), std::logic_error);
}

TEST(FormatExceptions, WorksAfterException)
{
    EXPECT_THROW(format("{", 1), BraceError);
    EXPECT_EQ(format("{0}", 1), "1");
}

