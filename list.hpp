#ifndef SJTU_LIST_HPP
#define SJTU_LIST_HPP

#include "exceptions.hpp"
#include "algorithm.hpp"

#include <climits>
#include <cstddef>

namespace sjtu {

template<typename T>
class list {
protected:
    class node {
    public:
        node *prev, *next;
        bool sentinel;
        union Storage { T val; char dummy; Storage() {} ~Storage() {} } data;
        node(bool s = false) : prev(this), next(this), sentinel(s) {}
        node(const T &v) : prev(nullptr), next(nullptr), sentinel(false) { new (&data.val) T(v); }
        ~node() { if (!sentinel) data.val.~T(); }
        T &value() { if (sentinel) throw invalid_iterator(); return data.val; }
        const T &value() const { if (sentinel) throw invalid_iterator(); return data.val; }
    };

protected:
    node *head;
    size_t len;

    node *insert(node *pos, node *cur) {
        cur->prev = pos->prev;
        cur->next = pos;
        pos->prev->next = cur;
        pos->prev = cur;
        return cur;
    }
    node *erase(node *pos) {
        pos->prev->next = pos->next;
        pos->next->prev = pos->prev;
        return pos;
    }

    static bool less_eq(const T &a, const T &b) { return !(b < a); }

public:
    class const_iterator;
    class iterator {
    private:
        node *cur;
        const list<T> *owner;
    public:
        iterator() : cur(nullptr), owner(nullptr) {}
        iterator(node *c, const list<T> *o) : cur(c), owner(o) {}
        iterator operator++(int) {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            iterator tmp = *this;
            cur = cur->next;
            return tmp;
        }
        iterator &operator++() {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            cur = cur->next;
            return *this;
        }
        iterator operator--(int) {
            if (owner == nullptr || cur == nullptr) throw invalid_iterator();
            iterator tmp = *this;
            if (cur == owner->head) {
                if (owner->len == 0) throw invalid_iterator();
                cur = owner->head->prev;
            } else {
                cur = cur->prev;
            }
            return tmp;
        }
        iterator &operator--() {
            if (owner == nullptr || cur == nullptr) throw invalid_iterator();
            if (cur == owner->head) {
                if (owner->len == 0) throw invalid_iterator();
                cur = owner->head->prev;
            } else {
                cur = cur->prev;
            }
            return *this;
        }
        T &operator*() const {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            return cur->data.val;
        }
        T *operator->() const {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            return &cur->data.val;
        }
        bool operator==(const iterator &rhs) const { return owner == rhs.owner && cur == rhs.cur; }
        bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && cur == rhs.cur; }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
        bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
        friend class list<T>;
        friend class const_iterator;
    };

    class const_iterator {
    private:
        const node *cur;
        const list<T> *owner;
    public:
        const_iterator() : cur(nullptr), owner(nullptr) {}
        const_iterator(const node *c, const list<T> *o) : cur(c), owner(o) {}
        const_iterator(const iterator &it) : cur(it.cur), owner(it.owner) {}
        const_iterator operator++(int) {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            const_iterator tmp = *this;
            cur = cur->next;
            return tmp;
        }
        const_iterator &operator++() {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            cur = cur->next;
            return *this;
        }
        const_iterator operator--(int) {
            if (owner == nullptr || cur == nullptr) throw invalid_iterator();
            const_iterator tmp = *this;
            if (cur == owner->head) {
                if (owner->len == 0) throw invalid_iterator();
                cur = owner->head->prev;
            } else {
                cur = cur->prev;
            }
            return tmp;
        }
        const_iterator &operator--() {
            if (owner == nullptr || cur == nullptr) throw invalid_iterator();
            if (cur == owner->head) {
                if (owner->len == 0) throw invalid_iterator();
                cur = owner->head->prev;
            } else {
                cur = cur->prev;
            }
            return *this;
        }
        const T &operator*() const {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            return cur->data.val;
        }
        const T *operator->() const {
            if (owner == nullptr || cur == nullptr || cur == owner->head) throw invalid_iterator();
            return &cur->data.val;
        }
        bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && cur == rhs.cur; }
        bool operator==(const iterator &rhs) const { return owner == rhs.owner && cur == rhs.cur; }
        bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
        friend class list<T>;
        friend class iterator;
    };


    list() : head(new node(true)), len(0) {}
    list(const list &other) : head(new node(true)), len(0) {
        for (node *p = other.head->next; p != other.head; p = p->next) push_back(p->data.val);
    }
    virtual ~list() { clear(); delete head; }
    list &operator=(const list &other) {
        if (this == &other) return *this;
        clear();
        for (node *p = other.head->next; p != other.head; p = p->next) push_back(p->data.val);
        return *this;
    }

    const T &front() const { if (len == 0) throw container_is_empty(); return head->next->data.val; }
    const T &back() const { if (len == 0) throw container_is_empty(); return head->prev->data.val; }

    iterator begin() { return iterator(len ? head->next : head, this); }
    const_iterator cbegin() const { return const_iterator(len ? head->next : head, this); }
    iterator end() { return iterator(head, this); }
    const_iterator cend() const { return const_iterator(head, this); }

    virtual bool empty() const { return len == 0; }
    virtual size_t size() const { return len; }

    virtual void clear() {
        node *p = head->next;
        while (p != head) {
            node *nxt = p->next;
            erase(p);
            delete p;
            p = nxt;
        }
        len = 0;
        head->next = head->prev = head;
    }

    virtual iterator insert(iterator pos, const T &value) {
        if (pos.owner != this || pos.cur == nullptr) throw invalid_iterator();
        node *cur = new node(value);
        insert(pos.cur, cur);
        ++len;
        return iterator(cur, this);
    }

    virtual iterator erase(iterator pos) {
        if (len == 0) throw container_is_empty();
        if (pos.owner != this || pos.cur == nullptr || pos.cur == head) throw invalid_iterator();
        node *nxt = pos.cur->next;
        erase(pos.cur);
        delete pos.cur;
        --len;
        return iterator(nxt, this);
    }

    void push_back(const T &value) { node *cur = new node(value); insert(head, cur); ++len; }
    void pop_back() { if (len == 0) throw container_is_empty(); node *p = head->prev; erase(p); delete p; --len; }
    void push_front(const T &value) { node *cur = new node(value); insert(head->next, cur); ++len; }
    void pop_front() { if (len == 0) throw container_is_empty(); node *p = head->next; erase(p); delete p; --len; }

    void sort() {
        if (len <= 1) return;
        head->prev->next = head; head->next->prev = head; // ensure circular pointers ok
        node *first = head->next;
        // detach sentinel
        head->prev->next = nullptr; head->next->prev = nullptr;
        // convert to linear list using next only
        node *tail = head->prev; // not used
        (void)tail;
        size_t n = len;
        first = merge_sort(first, n);
        // reconnect circular
        node *p = first, *last = nullptr;
        while (p) { last = p; p = p->next; }
        head->next = first; head->prev = last;
        first->prev = head; last->next = head;
    }

private:
    static node *advance_n(node *p, size_t n) { while (n--) p = p->next; return p; }
    static node *merge_sorted(node *a, size_t na, node *b, size_t nb) {
        node dummy(true); node *cur = &dummy; dummy.prev = nullptr; // linear chain
        while (na && nb) {
            if (b->data.val < a->data.val) {
                node *bn = b->next; b->prev = cur; cur->next = b; cur = b; b = bn; --nb;
            } else {
                node *an = a->next; a->prev = cur; cur->next = a; cur = a; a = an; --na;
            }
        }
        while (na) { node *an = a->next; a->prev = cur; cur->next = a; cur = a; a = an; --na; }
        while (nb) { node *bn = b->next; b->prev = cur; cur->next = b; cur = b; b = bn; --nb; }
        cur->next = nullptr;
        node *res = dummy.next; if (res) res->prev = nullptr; return res;
    }
    static node *merge_sort(node *first, size_t n) {
        if (n <= 1) { if (first) { first->prev = nullptr; first->next = nullptr; } return first; }
        size_t mid = n >> 1;
        node *right = advance_n(first, mid);
        node *left_sorted = merge_sort(first, mid);
        node *right_sorted = merge_sort(right, n - mid);
        return merge_sorted(left_sorted, mid, right_sorted, n - mid);
    }

public:
    void merge(list &other) {
        if (this == &other || other.len == 0) return;
        node *a = head->next;
        node *b = other.head->next;
        while (a != head && b != other.head) {
            if (b->data.val < a->data.val) {
                node *bn = b->next;
                // remove b from other
                b->prev->next = b->next;
                b->next->prev = b->prev;
                // insert b before a in this
                b->prev = a->prev; b->next = a; a->prev->next = b; a->prev = b;
                ++len; --other.len;
                b = bn;
            } else {
                // equal case: prefer a, so advance a
                a = a->next;
            }
        }
        while (b != other.head) {
            node *bn = b->next;
            b->prev->next = b->next; b->next->prev = b->prev;
            b->prev = head->prev; b->next = head; head->prev->next = b; head->prev = b;
            ++len; --other.len;
            b = bn;
        }
        // make other empty
        other.head->next = other.head->prev = other.head;
    }

    void reverse() {
        if (len <= 1) return;
        node *p = head;
        do { node *tmp = p->next; p->next = p->prev; p->prev = tmp; p = tmp; } while (p != head);
    }

    void unique() {
        if (len <= 1) return;
        node *p = head->next;
        while (p != head) {
            node *q = p->next;
            while (q != head) {
                if (p->data.val == q->data.val) {
                    node *qn = q->next;
                    erase(q); delete q; --len; q = qn;
                } else break;
            }
            p = p->next;
        }
    }
};

}

#endif //SJTU_LIST_HPP
