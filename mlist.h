#pragma once
#include <memory>
#include <cstddef>
#include <utility>
#include <initializer_list>

template <typename T, typename Alloc = std::allocator<T>>
class MyForwardList {
private:
    struct Node {
        Node* next;
        T value;

        Node(const T& v) : next(nullptr), value(v) {}
        Node(T&& v) : next(nullptr), value(std::move(v)) {}
    };

    using NodeAlloc = typename Alloc::template rebind<Node>::other;
    using NodeTraits = std::allocator_traits<NodeAlloc>;

public:
    // Итератор
    struct iterator {
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using reference = T&;
        using pointer = T*;
        using difference_type = std::ptrdiff_t;

        iterator(Node* n = nullptr) : node(n) {}

        reference operator*() const { return node->value; }
        pointer operator->() const { return &node->value; }

        iterator& operator++() {
            node = node->next;
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const iterator& o) const { return node == o.node; }
        bool operator!=(const iterator& o) const { return node != o.node; }

    private:
        Node* node;
        friend class MyForwardList;
    };

    // Константный итератор
    struct const_iterator {
        using iterator_category = std::forward_iterator_tag;
        using value_type = const T;
        using reference = const T&;
        using pointer = const T*;
        using difference_type = std::ptrdiff_t;

        const_iterator(Node* n = nullptr) : node(n) {}

        reference operator*() const { return node->value; }
        pointer operator->() const { return &node->value; }

        const_iterator& operator++() {
            node = node->next;
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const const_iterator& o) const { return node == o.node; }
        bool operator!=(const const_iterator& o) const { return node != o.node; }

    private:
        Node* node;
        friend class MyForwardList;
    };

    // Конструкторы
    MyForwardList() : head(nullptr), tail(nullptr), sz(0), alloc() {}

    explicit MyForwardList(const Alloc& a)
        : head(nullptr), tail(nullptr), sz(0), alloc(a) {}

    MyForwardList(std::initializer_list<T> init, const Alloc& a = Alloc())
        : head(nullptr), tail(nullptr), sz(0), alloc(a) {
        for (const T& val : init)
            push_back(val);
    }

    ~MyForwardList() { clear(); }

    // Итераторы
    iterator begin() noexcept { return iterator(head); }
    iterator end() noexcept { return iterator(nullptr); }

    const_iterator begin() const noexcept { return const_iterator(head); }
    const_iterator end() const noexcept { return const_iterator(nullptr); }

    const_iterator cbegin() const noexcept { return const_iterator(head); }
    const_iterator cend() const noexcept { return const_iterator(nullptr); }

    // Методы
    void push_back(const T& value) {
        Node* node = NodeTraits::allocate(alloc, 1);
        NodeTraits::construct(alloc, node, value);
        append(node);
    }

    void push_back(T&& value) {
        Node* node = NodeTraits::allocate(alloc, 1);
        NodeTraits::construct(alloc, node, std::move(value));
        append(node);
    }

    std::size_t size() const noexcept { return sz; }
    bool empty() const noexcept { return sz == 0; }

    void clear() noexcept {
        Node* cur = head;
        while (cur) {
            Node* nxt = cur->next;
            NodeTraits::destroy(alloc, cur);
            NodeTraits::deallocate(alloc, cur, 1);
            cur = nxt;
        }
        head = tail = nullptr;
        sz = 0;
    }

private:
    Node* head;
    Node* tail;
    std::size_t sz;
    NodeAlloc alloc;

    void append(Node* node) {
        node->next = nullptr;
        if (!head)
            head = tail = node;
        else {
            tail->next = node;
            tail = node;
        }
        sz++;
    }
};