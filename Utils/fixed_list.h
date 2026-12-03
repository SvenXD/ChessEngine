#pragma once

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

    bool pushBack(const T& value)
    {
        if (count >= maxSize) {
            return false;
        }

        items[count] = value;
        count++;
        return true;
    }

    T& operator[](int index)
    {
        return items[index];
    }

    const T& operator[](int index) const
    {
        return items[index];
    }

private:
    T items[maxSize] = {};
    int count = 0;
};
