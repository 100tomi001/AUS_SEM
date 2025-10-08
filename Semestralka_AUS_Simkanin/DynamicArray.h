#pragma once

#include <cstddef>
#include <stdexcept>
#include <utility>

// Simple dynamic array implementation using a raw array under the hood.
// Provides push_back, operator[], size, capacity, reserve, clear, empty, npos, and iterators.

template<typename T>
class DynamicArray {
public:
    // Special value meaning "not found"
    static constexpr std::size_t npos = static_cast<std::size_t>(-1);

    // Constructor with optional initial capacity
    explicit DynamicArray(std::size_t initCap = 4)
        : _size(0),
        _capacity(initCap),
        _data(static_cast<T*>(::operator new(sizeof(T)* initCap))) {}

    // Range constructor
    template<typename It>
    DynamicArray(It beginIt, It endIt)
        : DynamicArray(endIt - beginIt) {
        for (It it = beginIt; it != endIt; ++it) {
            push_back(*it);
        }
    }

    // Copy constructor
    DynamicArray(const DynamicArray& other)
        : _size(other._size),
        _capacity(other._capacity),
        _data(static_cast<T*>(::operator new(sizeof(T)* other._capacity))) {
        for (std::size_t i = 0; i < _size; ++i) {
            new(&_data[i]) T(other._data[i]);
        }
    }

    // Move constructor
    DynamicArray(DynamicArray&& other) noexcept
        : _size(other._size),
        _capacity(other._capacity),
        _data(other._data) {
        other._data = nullptr;
        other._size = 0;
        other._capacity = 0;
    }

    // Destructor
    ~DynamicArray() {
        clear();
        ::operator delete(_data);
    }

    // Copy assignment
    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            clear();
            ::operator delete(_data);

            _capacity = other._capacity;
            _size = other._size;
            _data = static_cast<T*>(::operator new(sizeof(T) * _capacity));
            for (std::size_t i = 0; i < _size; ++i) {
                new(&_data[i]) T(other._data[i]);
            }
        }
        return *this;
    }

    // Move assignment
    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            clear();
            ::operator delete(_data);

            _data = other._data;
            _size = other._size;
            _capacity = other._capacity;

            other._data = nullptr;
            other._size = 0;
            other._capacity = 0;
        }
        return *this;
    }

    // Add element to end (lvalue)
    void push_back(const T& value) {
        if (_size == _capacity) {
            resize(_capacity ? _capacity * 2 : 1);
        }
        new(&_data[_size]) T(value);
        ++_size;
    }

    // Add element to end (rvalue)
    void push_back(T&& value) {
        if (_size == _capacity) {
            resize(_capacity ? _capacity * 2 : 1);
        }
        new(&_data[_size]) T(std::move(value));
        ++_size;
    }

    // Access element (unchecked)
    T& operator[](std::size_t index) {
        if (index >= _size) throw std::out_of_range("Index out of range");
        return _data[index];
    }
    const T& operator[](std::size_t index) const {
        if (index >= _size) throw std::out_of_range("Index out of range");
        return _data[index];
    }

    // Current number of elements
    std::size_t size() const noexcept { return _size; }

    // Check if empty
    bool empty() const noexcept { return _size == 0; }

    // Current capacity of the underlying buffer
    std::size_t capacity() const noexcept { return _capacity; }

    // Reserve at least newCap
    void reserve(std::size_t newCap) {
        if (newCap > _capacity) {
            resize(newCap);
        }
    }

    // Destroy all elements
    void clear() noexcept {
        for (std::size_t i = 0; i < _size; ++i) {
            _data[i].~T();
        }
        _size = 0;
    }

    // Iterators
    T* begin() noexcept { return _data; }
    T* end()   noexcept { return _data + _size; }
    const T* begin() const noexcept { return _data; }
    const T* end()   const noexcept { return _data + _size; }

private:
    void resize(std::size_t newCap) {
        T* newData = static_cast<T*>(::operator new(sizeof(T) * newCap));
        // Move existing elements over
        for (std::size_t i = 0; i < _size; ++i) {
            new(&newData[i]) T(std::move(_data[i]));
            _data[i].~T();
        }
        ::operator delete(_data);
        _data = newData;
        _capacity = newCap;
    }

    std::size_t _size;
    std::size_t _capacity;
    T* _data;
};
