#include <iostream>
#include <string>

#include "format.hpp"

int main()
{
    std::cout << format("{1}+{1} = {0}", 2, "one") << std::endl;
    std::cout << format("{0} любит {1}, а {1} любит {0}", "Вася", 3.5) << std::endl;

    // сломанные строки, ловим свои исключения
    const char *bad[] = {"{0} {", "abc }", "{x}", "{5}"};

    for (const char *s : bad)
    {
        try
        {
            std::cout << format(s, 1, 2) << std::endl;
        }
        catch (const BraceError &e)
        {
            std::cout << "ошибка скобок: " << e.what() << std::endl;
        }
        catch (const ArgumentError &e)
        {
            std::cout << "ошибка аргументов: " << e.what() << std::endl;
        }
        catch (const FormatError &e)
        {
            std::cout << "другая ошибка: " << e.what() << std::endl;
        }
    }

    return 0;
}
