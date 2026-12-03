#pragma once

#include <stdexcept>

template <typename T, int maxSize>
class FixedList {
public:
    int size() const
    {
        return count;
    }

    int capacity() const
    {
        return maxSize;
    }

    bool empty() const
    {
        return count == 0;
    }

    void clear()
    {
        count = 0;
    }

    void pushBack(const T& value)
    {
        if (count >= maxSize) {
            throw std::length_error("FixedList is full");
        }

        items[count] = value;
        count++;
    }

    T& operator[](int index)
    {
        return items[index];
    }

    const T& operator[](int index) const
    {
        return items[index];
    }

    T* begin()
    {
        return items;
    }

    T* end()
    {
        return items + count;
    }

    const T* begin() const
    {
        return items;
    }

    const T* end() const
    {
        return items + count;
    }

private:
    T items[maxSize] = {};
    int count = 0;
};
