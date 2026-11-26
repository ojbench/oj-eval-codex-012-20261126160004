#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
template<class Key, class T, class Hash = std::hash<Key>, class Equal = std::equal_to<Key>>
class linked_hashmap {
public:
    typedef pair<const Key, T> value_type;
private:
    struct node {
        value_type value;
        node *prev, *next, *bucket_next;
        size_t hash;
        node(const value_type &v, size_t h)
            : value(v), prev(nullptr), next(nullptr), bucket_next(nullptr), hash(h) {}
    };
    Hash hasher;
    Equal equal;
    size_t capacity = 16, length = 0;
    node **buckets;
    node *head = nullptr, *tail = nullptr;
    node *lookup(const Key &key, size_t h) const {
        for (node *p = buckets[h % capacity]; p; p = p->bucket_next)
            if (p->hash == h && equal(p->value.first, key)) return p;
        return nullptr;
    }
    void rehash(size_t new_capacity) {
        node **replacement = new node *[new_capacity]();
        // Resizing changes only bucket links, preserving iterators and references.
        for (node *p = head; p; p = p->next) {
            size_t index = p->hash % new_capacity;
            p->bucket_next = replacement[index];
            replacement[index] = p;
        }
        delete[] buckets;
        buckets = replacement;
        capacity = new_capacity;
    }
    node *append(const value_type &value, size_t h) {
        node *p = new node(value, h);
        try {
            if (length == capacity) rehash(capacity * 2);
        } catch (...) { delete p; throw; }
        size_t index = h % capacity;
        p->bucket_next = buckets[index];
        buckets[index] = p;
        p->prev = tail;
        if (tail) tail->next = p;
        else head = p;
        tail = p;
        ++length;
        return p;
    }
public:
    class const_iterator;
    class iterator {
        friend class linked_hashmap;
        friend class const_iterator;
        const linked_hashmap *owner = nullptr;
        node *pos = nullptr;
        iterator(const linked_hashmap *o, node *p) : owner(o), pos(p) {}
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = typename linked_hashmap::value_type;
        using pointer = value_type *;
        using reference = value_type &;
        using iterator_category = std::output_iterator_tag;
        iterator() = default;
        iterator(const iterator &) = default;
        iterator &operator++() {
            if (!owner || !pos) throw invalid_iterator();
            pos = pos->next;
            return *this;
        }
        iterator operator++(int) { iterator old = *this; ++*this; return old; }
        iterator &operator--() {
            if (!owner || pos == owner->head) throw invalid_iterator();
            pos = pos ? pos->prev : owner->tail;
            return *this;
        }
        iterator operator--(int) { iterator old = *this; --*this; return old; }
        reference operator*() const {
            if (!owner || !pos) throw invalid_iterator();
            return pos->value;
        }
        pointer operator->() const noexcept { return pos ? &pos->value : nullptr; }
        bool operator==(const iterator &rhs) const { return owner == rhs.owner && pos == rhs.pos; }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
        bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && pos == rhs.pos; }
        bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
    };
    class const_iterator {
        friend class linked_hashmap;
        friend class iterator;
        const linked_hashmap *owner = nullptr;
        node *pos = nullptr;
        const_iterator(const linked_hashmap *o, node *p) : owner(o), pos(p) {}
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = typename linked_hashmap::value_type;
        using pointer = const value_type *;
        using reference = const value_type &;
        using iterator_category = std::output_iterator_tag;
        const_iterator() = default;
        const_iterator(const const_iterator &) = default;
        const_iterator(const iterator &it) : owner(it.owner), pos(it.pos) {}
        const_iterator &operator++() {
            if (!owner || !pos) throw invalid_iterator();
            pos = pos->next;
            return *this;
        }
        const_iterator operator++(int) { const_iterator old = *this; ++*this; return old; }
        const_iterator &operator--() {
            if (!owner || pos == owner->head) throw invalid_iterator();
            pos = pos ? pos->prev : owner->tail;
            return *this;
        }
        const_iterator operator--(int) { const_iterator old = *this; --*this; return old; }
        reference operator*() const {
            if (!owner || !pos) throw invalid_iterator();
            return pos->value;
        }
        pointer operator->() const noexcept { return pos ? &pos->value : nullptr; }
        bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && pos == rhs.pos; }
        bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
        bool operator==(const iterator &rhs) const { return owner == rhs.owner && pos == rhs.pos; }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
    };
    linked_hashmap() : buckets(new node *[capacity]()) {}
    linked_hashmap(const linked_hashmap &other)
        : hasher(other.hasher), equal(other.equal), capacity(other.capacity),
          buckets(new node *[capacity]()) {
        try {
            for (node *p = other.head; p; p = p->next) append(p->value, p->hash);
        } catch (...) { clear(); delete[] buckets; throw; }
    }
    linked_hashmap &operator=(const linked_hashmap &other) {
        if (this == &other) return *this;
        linked_hashmap copy(other);
        hasher = other.hasher;
        equal = other.equal;
        std::swap(capacity, copy.capacity);
        std::swap(length, copy.length);
        std::swap(buckets, copy.buckets);
        std::swap(head, copy.head);
        std::swap(tail, copy.tail);
        return *this;
    }
    ~linked_hashmap() { clear(); delete[] buckets; }
    T &at(const Key &key) {
        node *p = lookup(key, hasher(key));
        if (!p) throw index_out_of_bound();
        return p->value.second;
    }
    const T &at(const Key &key) const {
        node *p = lookup(key, hasher(key));
        if (!p) throw index_out_of_bound();
        return p->value.second;
    }
    T &operator[](const Key &key) {
        size_t h = hasher(key);
        node *p = lookup(key, h);
        if (!p) p = append(value_type(key, T()), h);
        return p->value.second;
    }
    const T &operator[](const Key &key) const { return at(key); }
    iterator begin() { return iterator(this, head); }
    const_iterator cbegin() const { return const_iterator(this, head); }
    iterator end() { return iterator(this, nullptr); }
    const_iterator cend() const { return const_iterator(this, nullptr); }
    bool empty() const { return length == 0; }
    size_t size() const { return length; }
    void clear() {
        while (head) {
            node *p = head;
            head = p->next;
            buckets[p->hash % capacity] = nullptr;
            delete p;
        }
        tail = nullptr;
        length = 0;
    }
    pair<iterator, bool> insert(const value_type &value) {
        size_t h = hasher(value.first);
        node *p = lookup(value.first, h);
        if (p) return pair<iterator, bool>(iterator(this, p), false);
        return pair<iterator, bool>(iterator(this, append(value, h)), true);
    }
    void erase(iterator pos) {
        if (pos.owner != this || !pos.pos) throw invalid_iterator();
        node *p = pos.pos;
        node **link = &buckets[p->hash % capacity];
        while (*link != p) link = &(*link)->bucket_next;
        *link = p->bucket_next;
        if (p->prev) p->prev->next = p->next;
        else head = p->next;
        if (p->next) p->next->prev = p->prev;
        else tail = p->prev;
        delete p;
        --length;
    }
    size_t count(const Key &key) const { return lookup(key, hasher(key)) ? 1 : 0; }
    iterator find(const Key &key) { return iterator(this, lookup(key, hasher(key))); }
    const_iterator find(const Key &key) const { return const_iterator(this, lookup(key, hasher(key))); }
};
}
#endif
