#ifndef FORMAT_HPP
#define FORMAT_HPP

#include <concepts>
#include <cstddef>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// то что можно вывести в std::ostream через <<
template <class T>
concept Printable = requires(std::ostream &out, T &&value)
{
    { out << std::forward<T>(value) } -> std::same_as<std::ostream &>;
};

// общий предок всех наших исключений, чтобы можно было ловить одним catch
class FormatError : public std::runtime_error
{
public:
    FormatError(const std::string &msg) : std::runtime_error(msg)
    {
    }
};

// что-то не так со скобками: одинокая {, одинокая }, {} , {abc} и т.д.
class BraceError : public FormatError
{
    size_t pos_;

public:
    BraceError(const std::string &msg, size_t pos)
        : FormatError(msg + " (позиция " + std::to_string(pos) + ")"), pos_(pos)
    {
    }

    size_t pos() const noexcept
    {
        return pos_;
    }
};

// в строке номер аргумента, а столько аргументов не передали
class ArgumentError : public FormatError
{
    size_t index_;
    size_t count_;

public:
    ArgumentError(size_t index, size_t count)
        : FormatError("нет аргумента с номером " + std::to_string(index) +
                      ", всего аргументов: " + std::to_string(count)),
          index_(index), count_(count)
    {
    }

    size_t index() const noexcept
    {
        return index_;
    }

    size_t count() const noexcept
    {
        return count_;
    }
};

namespace detail
{

// превращает один аргумент в строку через поток
template <Printable T>
std::string to_str(T &&value)
{
    std::ostringstream out;
    out << std::forward<T>(value);
    return out.str();
}

// сама работа - принимает уже готовые строки
inline std::string do_format(const std::string &fmt, const std::vector<std::string> &args)
{
    std::string result;
    size_t i = 0;

    while (i < fmt.size())
    {
        char c = fmt[i];

        if (c == '}')
        {
            throw BraceError("лишняя }", i);
        }

        if (c != '{')
        {
            result += c;
            i++;
            continue;
        }

        size_t start = i; // где открылась скобка, пригодится для сообщения
        i++;

        if (i >= fmt.size())
        {
            throw BraceError("строка закончилась после {", start);
        }
        if (fmt[i] < '0' || fmt[i] > '9')
        {
            throw BraceError("в {} должен быть номер аргумента", start);
        }

        size_t index = 0;
        while (i < fmt.size() && fmt[i] >= '0' && fmt[i] <= '9')
        {
            index = index * 10 + (fmt[i] - '0');
            if (index > 1000000) // чтобы не переполнилось, всё равно столько аргументов не бывает
                index = 1000000;
            i++;
        }

        if (i >= fmt.size() || fmt[i] != '}')
        {
            throw BraceError("{ не закрыта или внутри не только цифры", start);
        }
        i++; // пропускаем }

        if (index >= args.size())
        {
            throw ArgumentError(index, args.size());
        }
        result += args[index];
    }

    return result;
}

} // namespace detail

// Fmt шаблонный, а не const std::string& - иначе в C++20 вызов с std::string в аргументах
// путается с std::format (он находится через ADL) и компилятор говорит что неоднозначно
template <std::convertible_to<std::string> Fmt, Printable... Args>
std::string format(Fmt &&fmt_str, Args &&... args)
{
    const std::string fmt = std::forward<Fmt>(fmt_str);
    std::vector<std::string> strs;
    strs.reserve(sizeof...(args));
    // fold по запятой - вычисляется слева направо, так что порядок аргументов не собьётся
    (strs.push_back(detail::to_str(std::forward<Args>(args))), ...);
    return detail::do_format(fmt, strs);
}

#endif
