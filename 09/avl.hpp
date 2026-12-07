#ifndef AVL_HPP
#define AVL_HPP

#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace my
{

template <
    class Key,
    class T,
    class Compare = std::less<Key>,
    class Allocator = std::allocator<std::pair<const Key, T> > >
class avl
{
    struct Node
    {
        std::pair<const Key, T> data;
        Node *parent = nullptr;
        Node *left = nullptr;
        Node *right = nullptr;
        int height = 1;

        Node(const std::pair<const Key, T> &value) : data(value)
        {
        }

        Node(std::pair<const Key, T> &&value) : data(std::move(value))
        {
        }
    };

    template <bool IsConst>
    class iterator_impl
    {
        Node *node_ = nullptr;
        const avl *owner_ = nullptr;

        iterator_impl(Node *node, const avl *owner) : node_(node), owner_(owner)
        {
        }

        template <bool>
        friend class iterator_impl;
        friend class avl;

    public:
        typedef std::bidirectional_iterator_tag iterator_category;
        typedef std::pair<const Key, T> value_type;
        typedef std::ptrdiff_t difference_type;
        typedef typename std::conditional<IsConst, const value_type *, value_type *>::type pointer;
        typedef typename std::conditional<IsConst, const value_type &, value_type &>::type reference;

        iterator_impl() = default;

        template <bool OtherConst,
                  typename std::enable_if<IsConst && !OtherConst, int>::type = 0>
        iterator_impl(const iterator_impl<OtherConst> &other)
            : node_(other.node_), owner_(other.owner_)
        {
        }

        reference operator*() const
        {
            return node_->data;
        }

        pointer operator->() const
        {
            return &node_->data;
        }

        iterator_impl &operator++()
        {
            if (node_ == nullptr)
                return *this;

            if (node_->right != nullptr)
            {
                node_ = avl::minimum(node_->right);
            }
            else
            {
                Node *parent = node_->parent;
                while (parent != nullptr && node_ == parent->right)
                {
                    node_ = parent;
                    parent = parent->parent;
                }
                node_ = parent;
            }
            return *this;
        }

        iterator_impl operator++(int)
        {
            iterator_impl old(*this);
            ++(*this);
            return old;
        }

        iterator_impl &operator--()
        {
            if (node_ == nullptr)
            {
                node_ = owner_->maximum(owner_->root_);
                return *this;
            }

            if (node_->left != nullptr)
            {
                node_ = avl::maximum(node_->left);
            }
            else
            {
                Node *parent = node_->parent;
                while (parent != nullptr && node_ == parent->left)
                {
                    node_ = parent;
                    parent = parent->parent;
                }
                node_ = parent;
            }
            return *this;
        }

        iterator_impl operator--(int)
        {
            iterator_impl old(*this);
            --(*this);
            return old;
        }

        template <bool OtherConst>
        bool operator==(const iterator_impl<OtherConst> &other) const
        {
            return node_ == other.node_;
        }

        template <bool OtherConst>
        bool operator!=(const iterator_impl<OtherConst> &other) const
        {
            return !(*this == other);
        }
    };

    typedef typename std::allocator_traits<Allocator>::template rebind_alloc<Node> NodeAllocator;

    Node *root_;
    std::size_t size_;
    Compare comp_;
    NodeAllocator alloc_;

    static int height(const Node *node)
    {
        return node == nullptr ? 0 : node->height;
    }

    static Node *minimum(Node *node)
    {
        if (node != nullptr)
            while (node->left != nullptr)
                node = node->left;
        return node;
    }

    static Node *maximum(Node *node)
    {
        if (node != nullptr)
            while (node->right != nullptr)
                node = node->right;
        return node;
    }

    static void update(Node *node)
    {
        int left_height = height(node->left);
        int right_height = height(node->right);
        node->height = 1 + (left_height > right_height ? left_height : right_height);
    }

    static int balance_factor(const Node *node)
    {
        return height(node->left) - height(node->right);
    }

    Node *rotate_left(Node *x)
    {
        Node *y = x->right;
        Node *parent = x->parent;

        x->right = y->left;
        if (x->right != nullptr)
            x->right->parent = x;

        y->left = x;
        x->parent = y;
        y->parent = parent;

        if (parent == nullptr)
            root_ = y;
        else if (parent->left == x)
            parent->left = y;
        else
            parent->right = y;

        update(x);
        update(y);
        return y;
    }

    Node *rotate_right(Node *x)
    {
        Node *y = x->left;
        Node *parent = x->parent;

        x->left = y->right;
        if (x->left != nullptr)
            x->left->parent = x;

        y->right = x;
        x->parent = y;
        y->parent = parent;

        if (parent == nullptr)
            root_ = y;
        else if (parent->left == x)
            parent->left = y;
        else
            parent->right = y;

        update(x);
        update(y);
        return y;
    }

    Node *balance(Node *node)
    {
        update(node);
        int bf = balance_factor(node);

        if (bf > 1)
        {
            if (balance_factor(node->left) < 0)
                rotate_left(node->left);
            return rotate_right(node);
        }
        if (bf < -1)
        {
            if (balance_factor(node->right) > 0)
                rotate_right(node->right);
            return rotate_left(node);
        }
        return node;
    }

    Node *create_node(const std::pair<const Key, T> &value)
    {
        Node *fresh = std::allocator_traits<NodeAllocator>::allocate(alloc_, 1);
        try
        {
            std::allocator_traits<NodeAllocator>::construct(alloc_, fresh, value);
        }
        catch (...)
        {
            std::allocator_traits<NodeAllocator>::deallocate(alloc_, fresh, 1);
            throw;
        }
        return fresh;
    }

    Node *create_node(std::pair<const Key, T> &&value)
    {
        Node *fresh = std::allocator_traits<NodeAllocator>::allocate(alloc_, 1);
        try
        {
            std::allocator_traits<NodeAllocator>::construct(alloc_, fresh, std::move(value));
        }
        catch (...)
        {
            std::allocator_traits<NodeAllocator>::deallocate(alloc_, fresh, 1);
            throw;
        }
        return fresh;
    }

    void destroy_node(Node *node)
    {
        std::allocator_traits<NodeAllocator>::destroy(alloc_, node);
        std::allocator_traits<NodeAllocator>::deallocate(alloc_, node, 1);
    }

    void destroy_tree(Node *node)
    {
        if (node == nullptr)
            return;
        destroy_tree(node->left);
        destroy_tree(node->right);
        destroy_node(node);
    }

    Node *find_node(const Key &key) const
    {
        Node *current = root_;
        while (current != nullptr)
        {
            if (comp_(key, current->data.first))
                current = current->left;
            else if (comp_(current->data.first, key))
                current = current->right;
            else
                return current;
        }
        return nullptr;
    }

    Node *insert_node(Node *node, Node *parent, Node *fresh)
    {
        if (node == nullptr)
        {
            fresh->parent = parent;
            return fresh;
        }

        if (comp_(fresh->data.first, node->data.first))
        {
            node->left = insert_node(node->left, node, fresh);
            node->left->parent = node;
        }
        else
        {
            node->right = insert_node(node->right, node, fresh);
            node->right->parent = node;
        }
        return balance(node);
    }

    void transplant(Node *old_node, Node *new_node)
    {
        if (old_node->parent == nullptr)
            root_ = new_node;
        else if (old_node == old_node->parent->left)
            old_node->parent->left = new_node;
        else
            old_node->parent->right = new_node;

        if (new_node != nullptr)
            new_node->parent = old_node->parent;
    }

    void rebalance_up(Node *node)
    {
        while (node != nullptr)
        {
            Node *parent = node->parent;
            balance(node);
            node = parent;
        }
    }

    void erase_node(Node *node)
    {
        Node *from = nullptr;

        if (node->left == nullptr)
        {
            from = node->parent;
            transplant(node, node->right);
        }
        else if (node->right == nullptr)
        {
            from = node->parent;
            transplant(node, node->left);
        }
        else
        {
            // следующий по порядку узел встаёт на место удаляемого
            Node *next = minimum(node->right);
            if (next->parent != node)
            {
                from = next->parent;
                transplant(next, next->right);
                next->right = node->right;
                next->right->parent = next;
            }
            else
            {
                from = next;
            }

            transplant(node, next);
            next->left = node->left;
            next->left->parent = next;
            update(next);
        }

        destroy_node(node);
        size_--;
        rebalance_up(from);
    }

    bool check_node(const Node *node, const Node *parent,
                    const Node *lower, const Node *upper,
                    std::size_t &count) const
    {
        if (node == nullptr)
            return true;
        if (node->parent != parent)
            return false;
        if (lower != nullptr && !comp_(lower->data.first, node->data.first))
            return false;
        if (upper != nullptr && !comp_(node->data.first, upper->data.first))
            return false;

        int expected_height = 1 + (height(node->left) > height(node->right)
                                       ? height(node->left)
                                       : height(node->right));
        if (node->height != expected_height)
            return false;
        if (balance_factor(node) < -1 || balance_factor(node) > 1)
            return false;

        count++;
        return check_node(node->left, node, lower, node, count) &&
               check_node(node->right, node, node, upper, count);
    }

public:
    typedef Key key_type;
    typedef T mapped_type;
    typedef std::pair<const Key, T> value_type;
    typedef Compare key_compare;
    typedef Allocator allocator_type;
    typedef std::size_t size_type;
    typedef std::ptrdiff_t difference_type;
    typedef value_type &reference;
    typedef const value_type &const_reference;
    typedef iterator_impl<false> iterator;
    typedef iterator_impl<true> const_iterator;
    typedef std::reverse_iterator<iterator> reverse_iterator;
    typedef std::reverse_iterator<const_iterator> const_reverse_iterator;

    avl() : root_(nullptr), size_(0), comp_(), alloc_()
    {
    }

    explicit avl(const Allocator &allocator)
        : root_(nullptr), size_(0), comp_(), alloc_(allocator)
    {
    }

    explicit avl(const Compare &compare, const Allocator &allocator = Allocator())
        : root_(nullptr), size_(0), comp_(compare), alloc_(allocator)
    {
    }

    avl(std::initializer_list<value_type> values,
        const Compare &compare = Compare(), const Allocator &allocator = Allocator())
        : root_(nullptr), size_(0), comp_(compare), alloc_(allocator)
    {
        try
        {
            for (const value_type &value : values)
                insert(value);
        }
        catch (...)
        {
            clear();
            throw;
        }
    }

    avl(const avl &other)
        : root_(nullptr), size_(0), comp_(other.comp_), alloc_(other.alloc_)
    {
        try
        {
            for (const value_type &value : other)
                insert(value);
        }
        catch (...)
        {
            clear();
            throw;
        }
    }

    avl(avl &&other) noexcept
        : root_(other.root_), size_(other.size_),
          comp_(std::move(other.comp_)), alloc_(std::move(other.alloc_))
    {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    avl &operator=(const avl &other)
    {
        if (this != &other)
        {
            clear();
            comp_ = other.comp_;
            for (const value_type &value : other)
                insert(value);
        }
        return *this;
    }

    avl &operator=(avl &&other) noexcept
    {
        if (this != &other)
        {
            clear();
            root_ = other.root_;
            size_ = other.size_;
            comp_ = std::move(other.comp_);
            alloc_ = std::move(other.alloc_);
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~avl()
    {
        clear();
    }

    allocator_type get_allocator() const
    {
        return allocator_type(alloc_);
    }

    std::pair<iterator, bool> insert(const value_type &value)
    {
        Node *old = find_node(value.first);
        if (old != nullptr)
            return std::make_pair(iterator(old, this), false);

        Node *fresh = create_node(value);
        root_ = insert_node(root_, nullptr, fresh);
        size_++;
        return std::make_pair(iterator(fresh, this), true);
    }

    std::pair<iterator, bool> insert(value_type &&value)
    {
        Node *old = find_node(value.first);
        if (old != nullptr)
            return std::make_pair(iterator(old, this), false);

        Node *fresh = create_node(std::move(value));
        root_ = insert_node(root_, nullptr, fresh);
        size_++;
        return std::make_pair(iterator(fresh, this), true);
    }

    T &operator[](const Key &key)
    {
        Node *node = find_node(key);
        if (node == nullptr)
            node = insert(value_type(key, T())).first.node_;
        return node->data.second;
    }

    T &operator[](Key &&key)
    {
        Node *node = find_node(key);
        if (node == nullptr)
            node = insert(value_type(std::move(key), T())).first.node_;
        return node->data.second;
    }

    T &at(const Key &key)
    {
        Node *node = find_node(key);
        if (node == nullptr)
            throw std::out_of_range("avl::at");
        return node->data.second;
    }

    const T &at(const Key &key) const
    {
        Node *node = find_node(key);
        if (node == nullptr)
            throw std::out_of_range("avl::at");
        return node->data.second;
    }

    iterator find(const Key &key)
    {
        return iterator(find_node(key), this);
    }

    const_iterator find(const Key &key) const
    {
        return const_iterator(find_node(key), this);
    }

    bool contains(const Key &key) const
    {
        return find_node(key) != nullptr;
    }

    bool empty() const noexcept
    {
        return size_ == 0;
    }

    size_type size() const noexcept
    {
        return size_;
    }

    void clear() noexcept
    {
        destroy_tree(root_);
        root_ = nullptr;
        size_ = 0;
    }

    iterator begin() noexcept
    {
        return iterator(minimum(root_), this);
    }

    const_iterator begin() const noexcept
    {
        return const_iterator(minimum(root_), this);
    }

    const_iterator cbegin() const noexcept
    {
        return const_iterator(minimum(root_), this);
    }

    iterator end() noexcept
    {
        return iterator(nullptr, this);
    }

    const_iterator end() const noexcept
    {
        return const_iterator(nullptr, this);
    }

    const_iterator cend() const noexcept
    {
        return const_iterator(nullptr, this);
    }

    reverse_iterator rbegin() noexcept
    {
        return reverse_iterator(end());
    }

    const_reverse_iterator rbegin() const noexcept
    {
        return const_reverse_iterator(end());
    }

    const_reverse_iterator crbegin() const noexcept
    {
        return const_reverse_iterator(cend());
    }

    reverse_iterator rend() noexcept
    {
        return reverse_iterator(begin());
    }

    const_reverse_iterator rend() const noexcept
    {
        return const_reverse_iterator(begin());
    }

    const_reverse_iterator crend() const noexcept
    {
        return const_reverse_iterator(cbegin());
    }

    iterator erase(const_iterator pos)
    {
        if (pos.node_ == nullptr)
            return end();

        iterator next(pos.node_, this);
        ++next;
        erase_node(pos.node_);
        return next;
    }

    size_type erase(const Key &key)
    {
        Node *node = find_node(key);
        if (node == nullptr)
            return 0;
        erase_node(node);
        return 1;
    }

    // этих двух методов нет в std::map, зато удобно проверять повороты
    int height() const
    {
        return height(root_);
    }

    bool check_avl() const
    {
        std::size_t count = 0;
        return check_node(root_, nullptr, nullptr, nullptr, count) && count == size_;
    }
};

} // namespace my

#endif
