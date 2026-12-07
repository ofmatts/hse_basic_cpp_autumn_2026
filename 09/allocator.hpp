#ifndef MY_ALLOCATOR_HPP
#define MY_ALLOCATOR_HPP

#include <cstddef>
#include <limits>
#include <new>
#include <utility>

namespace my
{

namespace detail
{
// общий счётчик нужен в тестах: rebind меняет T на тип узла
inline std::size_t allocated_blocks = 0;
}

template <class T>
class allocator
{
public:
    typedef T value_type;
    typedef std::size_t size_type;
    typedef std::ptrdiff_t difference_type;

    template <class U>
    struct rebind
    {
        typedef allocator<U> other;
    };

    allocator() noexcept = default;

    template <class U>
    allocator(const allocator<U> &) noexcept
    {
    }

    T *allocate(std::size_t n)
    {
        if (n > max_size())
            throw std::bad_alloc();

        T *result = static_cast<T *>(::operator new(n * sizeof(T)));
        detail::allocated_blocks++;
        return result;
    }

    void deallocate(T *p, std::size_t) noexcept
    {
        if (p != nullptr)
        {
            ::operator delete(p);
            detail::allocated_blocks--;
        }
    }

    template <class U, class... Args>
    void construct(U *p, Args &&...args)
    {
        ::new (static_cast<void *>(p)) U(std::forward<Args>(args)...);
    }

    template <class U>
    void destroy(U *p)
    {
        p->~U();
    }

    std::size_t max_size() const noexcept
    {
        return std::numeric_limits<std::size_t>::max() / sizeof(T);
    }
};

template <class T, class U>
bool operator==(const allocator<T> &, const allocator<U> &) noexcept
{
    return true;
}

template <class T, class U>
bool operator!=(const allocator<T> &, const allocator<U> &) noexcept
{
    return false;
}

inline std::size_t allocated_blocks()
{
    return detail::allocated_blocks;
}

} // namespace my

#endif
