#ifndef CONTAINERS_H
#define CONTAINERS_H

#include <cstddef>
#include <stdexcept>
#include <utility>

// ============================================================================
// Динамический массив (аналог std::vector без использования STL-контейнеров)
// ============================================================================
template <typename T>
class DynamicArray {
public:
    DynamicArray() : data_(NULL), size_(0), capacity_(0) {}

    explicit DynamicArray(std::size_t count, const T& value = T())
        : data_(NULL), size_(0), capacity_(0) {
        if (count > 0) {
            reallocate(count);
            for (std::size_t i = 0; i < count; ++i) {
                data_[i] = value;
            }
            size_ = count;
        }
    }

    DynamicArray(const DynamicArray& other)
        : data_(NULL), size_(0), capacity_(0) {
        if (other.size_ > 0) {
            reallocate(other.size_);
            for (std::size_t i = 0; i < other.size_; ++i) {
                data_[i] = other.data_[i];
            }
            size_ = other.size_;
        }
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = NULL;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            DynamicArray tmp(other);
            swap(tmp);
        }
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            size_ = other.size_;
            capacity_ = other.capacity_;
            other.data_ = NULL;
            other.size_ = 0;
            other.capacity_ = 0;
        }
        return *this;
    }

    ~DynamicArray() {
        delete[] data_;
    }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    void reserve(std::size_t newCapacity) {
        if (newCapacity > capacity_) {
            reallocate(newCapacity);
        }
    }

    void assign(std::size_t count, const T& value) {
        clear();
        if (count > capacity_) {
            reallocate(count);
        }
        for (std::size_t i = 0; i < count; ++i) {
            data_[i] = value;
        }
        size_ = count;
    }

    void push_back(const T& value) {
        if (size_ == capacity_) {
            reallocate(capacity_ == 0 ? 8 : capacity_ * 2);
        }
        data_[size_++] = value;
    }

    void push_back(T&& value) {
        if (size_ == capacity_) {
            reallocate(capacity_ == 0 ? 8 : capacity_ * 2);
        }
        data_[size_++] = std::move(value);
    }

    void pop_back() {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray::pop_back on empty array");
        }
        --size_;
    }

    void clear() noexcept {
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return size_ == 0; }

    T& operator[](std::size_t index) { return data_[index]; }
    const T& operator[](std::size_t index) const { return data_[index]; }

    T& at(std::size_t index) {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::at index out of range");
        }
        return data_[index];
    }

    const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("DynamicArray::at index out of range");
        }
        return data_[index];
    }

    T& back() {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray::back on empty array");
        }
        return data_[size_ - 1];
    }

    const T& back() const {
        if (size_ == 0) {
            throw std::out_of_range("DynamicArray::back on empty array");
        }
        return data_[size_ - 1];
    }

    T* begin() noexcept { return data_; }
    T* end() noexcept { return data_ + size_; }
    const T* begin() const noexcept { return data_; }
    const T* end() const noexcept { return data_ + size_; }

private:
    void reallocate(std::size_t newCapacity) {
        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < size_; ++i) {
            newData[i] = std::move(data_[i]);
        }
        delete[] data_;
        data_ = newData;
        capacity_ = newCapacity;
    }

    T* data_;
    std::size_t size_;
    std::size_t capacity_;
};

// ============================================================================
// Двусвязный список (базовая структура для стека и очереди)
// ============================================================================
template <typename T>
class DoublyLinkedList {
private:
    struct Node {
        T value;
        Node* prev;
        Node* next;
        explicit Node(const T& v) : value(v), prev(NULL), next(NULL) {}
        explicit Node(T&& v) : value(std::move(v)), prev(NULL), next(NULL) {}
    };

public:
    DoublyLinkedList() : head_(NULL), tail_(NULL), size_(0) {}

    DoublyLinkedList(const DoublyLinkedList& other)
        : head_(NULL), tail_(NULL), size_(0) {
        for (Node* cur = other.head_; cur != NULL; cur = cur->next) {
            push_back(cur->value);
        }
    }

    DoublyLinkedList(DoublyLinkedList&& other) noexcept
        : head_(other.head_), tail_(other.tail_), size_(other.size_) {
        other.head_ = NULL;
        other.tail_ = NULL;
        other.size_ = 0;
    }

    DoublyLinkedList& operator=(const DoublyLinkedList& other) {
        if (this != &other) {
            DoublyLinkedList tmp(other);
            swap(tmp);
        }
        return *this;
    }

    DoublyLinkedList& operator=(DoublyLinkedList&& other) noexcept {
        if (this != &other) {
            clear();
            head_ = other.head_;
            tail_ = other.tail_;
            size_ = other.size_;
            other.head_ = NULL;
            other.tail_ = NULL;
            other.size_ = 0;
        }
        return *this;
    }

    ~DoublyLinkedList() {
        clear();
    }

    void swap(DoublyLinkedList& other) noexcept {
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
        std::swap(size_, other.size_);
    }

    void push_front(const T& value) {
        Node* node = new Node(value);
        linkFront(node);
    }

    void push_back(const T& value) {
        Node* node = new Node(value);
        linkBack(node);
    }

    void push_back(T&& value) {
        Node* node = new Node(std::move(value));
        linkBack(node);
    }

    void pop_front() {
        if (head_ == NULL) {
            throw std::out_of_range("DoublyLinkedList::pop_front on empty list");
        }
        Node* old = head_;
        head_ = head_->next;
        if (head_ != NULL) {
            head_->prev = NULL;
        } else {
            tail_ = NULL;
        }
        delete old;
        --size_;
    }

    void pop_back() {
        if (tail_ == NULL) {
            throw std::out_of_range("DoublyLinkedList::pop_back on empty list");
        }
        Node* old = tail_;
        tail_ = tail_->prev;
        if (tail_ != NULL) {
            tail_->next = NULL;
        } else {
            head_ = NULL;
        }
        delete old;
        --size_;
    }

    T& front() {
        if (head_ == NULL) {
            throw std::out_of_range("DoublyLinkedList::front on empty list");
        }
        return head_->value;
    }

    const T& front() const {
        if (head_ == NULL) {
            throw std::out_of_range("DoublyLinkedList::front on empty list");
        }
        return head_->value;
    }

    T& back() {
        if (tail_ == NULL) {
            throw std::out_of_range("DoublyLinkedList::back on empty list");
        }
        return tail_->value;
    }

    const T& back() const {
        if (tail_ == NULL) {
            throw std::out_of_range("DoublyLinkedList::back on empty list");
        }
        return tail_->value;
    }

    void clear() noexcept {
        Node* cur = head_;
        while (cur != NULL) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_ = NULL;
        tail_ = NULL;
        size_ = 0;
    }

    std::size_t size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }

private:
    void linkFront(Node* node) {
        node->next = head_;
        if (head_ != NULL) {
            head_->prev = node;
        } else {
            tail_ = node;
        }
        head_ = node;
        ++size_;
    }

    void linkBack(Node* node) {
        node->prev = tail_;
        if (tail_ != NULL) {
            tail_->next = node;
        } else {
            head_ = node;
        }
        tail_ = node;
        ++size_;
    }

    Node* head_;
    Node* tail_;
    std::size_t size_;
};

// ============================================================================
// Стек (LIFO) на базе двусвязного списка — используется в итеративном DFS
// ============================================================================
template <typename T>
class Stack {
public:
    void push(const T& value) { list_.push_back(value); }
    void pop() { list_.pop_back(); }
    T& top() { return list_.back(); }
    const T& top() const { return list_.back(); }
    bool empty() const noexcept { return list_.empty(); }
    std::size_t size() const noexcept { return list_.size(); }

private:
    DoublyLinkedList<T> list_;
};

// ============================================================================
// Очередь (FIFO) на базе двусвязного списка — используется в BFS
// ============================================================================
template <typename T>
class Queue {
public:
    void push(const T& value) { list_.push_back(value); }
    void pop() { list_.pop_front(); }
    T& front() { return list_.front(); }
    const T& front() const { return list_.front(); }
    bool empty() const noexcept { return list_.empty(); }
    std::size_t size() const noexcept { return list_.size(); }

private:
    DoublyLinkedList<T> list_;
};

#endif // CONTAINERS_H
