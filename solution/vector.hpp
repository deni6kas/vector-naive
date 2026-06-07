#pragma once

#include <cstddef>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>
#include "vector_config.hpp"

namespace lab_vector_naive {

template <typename T, typename Alloc = std::allocator<T>>
class Storage {
    T *m_buffer;
    std::size_t m_capacity;

public:
    explicit Storage(std::size_t capacity)
        : m_buffer(nullptr), m_capacity(capacity) {
        if (capacity != 0) {
            m_buffer = Alloc().allocate(capacity);
        }
    }

    Storage(Storage &&other) VECTOR_NOEXCEPT
        : m_buffer(std::exchange(other.m_buffer, nullptr)),
          m_capacity(std::exchange(other.m_capacity, 0)) {
    }

    Storage(const Storage &) = delete;
    Storage &operator=(const Storage &) = delete;

    Storage &operator=(Storage &&other) VECTOR_NOEXCEPT {
        if (this != &other) {
            if (m_capacity != 0) {
                Alloc().deallocate(m_buffer, m_capacity);
            }
            m_buffer = std::exchange(other.m_buffer, nullptr);
            m_capacity = std::exchange(other.m_capacity, 0);
        }
        return *this;
    }

    T *operator[](std::size_t index) VECTOR_NOEXCEPT {
        return m_buffer + index;
    }

    const T *operator[](std::size_t index) const VECTOR_NOEXCEPT {
        return m_buffer + index;
    }

    void swap(Storage &other) VECTOR_NOEXCEPT {
        std::swap(m_buffer, other.m_buffer);
        std::swap(m_capacity, other.m_capacity);
    }

    template <typename, typename>
    friend class vector;

    ~Storage() VECTOR_NOEXCEPT {
        if (m_capacity != 0) {
            Alloc().deallocate(m_buffer, m_capacity);
        }
    }
};

template <typename T, typename Alloc = std::allocator<T>>
class vector {
    Storage<T, Alloc> m_data;
    std::size_t m_size = 0;

    static std::size_t capacity_for(std::size_t n) VECTOR_NOEXCEPT {
        if (n == 0) {
            return 0;
        }
        std::size_t result = 1;
        while (result < n) {
            result *= 2;
        }
        return result;
    }

public:
    vector() VECTOR_NOEXCEPT : m_data(0) {
    }

    explicit vector(std::size_t n) : m_data(capacity_for(n)) {
        for (std::size_t i = 0; i < n; ++i) {
            new (m_data[i]) T();
        }
        m_size = n;
    }

    vector(std::size_t n, const T &copy) : m_data(capacity_for(n)) {
        for (std::size_t i = 0; i < n; ++i) {
            new (m_data[i]) T(copy);
        }
        m_size = n;
    }

    vector(std::size_t n, T &&copy) : m_data(capacity_for(n)) {
        for (std::size_t i = 0; i < n; ++i) {
            if (n == 1) {
                new (m_data[i]) T(std::move(copy));
            } else {
                new (m_data[i]) T(copy);
            }
        }
        m_size = n;
    }

    vector(const vector &other) : m_data(capacity_for(other.m_size)) {
        for (std::size_t i = 0; i < other.m_size; ++i) {
            new (m_data[i]) T(other[i]);
        }
        m_size = other.m_size;
    }

    vector(vector &&other) VECTOR_NOEXCEPT
        : m_data(std::move(other.m_data)),
          m_size(std::exchange(other.m_size, 0)) {
    }

    vector &operator=(const vector &other) {
        if (this == &other) {
            return *this;
        }
        if (capacity() < other.m_size) {
            Storage<T, Alloc> temp_data(capacity_for(other.m_size));
            for (std::size_t i = 0; i < other.m_size; ++i) {
                new (temp_data[i]) T(other[i]);
            }
            clear();
            m_data.swap(temp_data);
        } else {
            const std::size_t common_size =
                m_size < other.m_size ? m_size : other.m_size;
            for (std::size_t i = 0; i < common_size; ++i) {
                (*m_data[i]) = other[i];
            }
            for (std::size_t i = common_size; i < other.m_size; ++i) {
                new (m_data[i]) T(other[i]);
            }
            for (std::size_t i = other.m_size; i < m_size; ++i) {
                m_data[i]->~T();
            }
        }
        m_size = other.m_size;
        return *this;
    }

    vector &operator=(vector &&other) VECTOR_NOEXCEPT {
        if (this == &other) {
            return *this;
        }
        clear();
        m_data.swap(other.m_data);
        m_size = std::exchange(other.m_size, 0);
        return *this;
    }

    T &operator[](std::size_t k) & VECTOR_NOEXCEPT {
        return *m_data[k];
    }

    const T &operator[](std::size_t k) const &VECTOR_NOEXCEPT {
        return *m_data[k];
    }

    T &&operator[](std::size_t k) && VECTOR_NOEXCEPT {
        return std::move(*m_data[k]);
    }

    T &at(std::size_t k) & {
        if (k >= m_size) {
            throw std::out_of_range("vector::at");
        }
        return *m_data[k];
    }

    const T &at(std::size_t k) const & {
        if (k >= m_size) {
            throw std::out_of_range("vector::at");
        }
        return *m_data[k];
    }

    T &&at(std::size_t k) && {
        if (k >= m_size) {
            throw std::out_of_range("vector::at");
        }
        return std::move(*m_data[k]);
    }

    void reserve(std::size_t k) {
        if (capacity() >= k) {
            return;
        }
        Storage<T, Alloc> new_data(capacity_for(k));
        for (std::size_t i = 0; i < m_size; ++i) {
            new (new_data[i]) T(std::move(*m_data[i]));
        }
        for (std::size_t i = 0; i < m_size; ++i) {
            m_data[i]->~T();
        }
        m_data.swap(new_data);
    }

    void push_back(const T &object) {
        if (m_size < capacity()) {
            new (m_data[m_size]) T(object);
        } else {
            T temp(object);
            reserve(m_size + 1);
            new (m_data[m_size]) T(std::move(temp));
        }
        ++m_size;
    }

    void push_back(T &&object) {
        if (m_size < capacity()) {
            new (m_data[m_size]) T(std::move(object));
        } else {
            reserve(m_size + 1);
            new (m_data[m_size]) T(std::move(object));
        }
        ++m_size;
    }

    void resize(std::size_t k) {
        if (k > m_size) {
            reserve(k);
            for (std::size_t i = m_size; i < k; ++i) {
                new (m_data[i]) T();
            }
        } else {
            for (std::size_t i = k; i < m_size; ++i) {
                m_data[i]->~T();
            }
        }
        m_size = k;
    }

    void resize(std::size_t k, const T &copy) {
        if (k > m_size) {
            T temp(copy);
            reserve(k);
            for (std::size_t i = m_size; i < k; ++i) {
                new (m_data[i]) T(temp);
            }
        } else {
            for (std::size_t i = k; i < m_size; ++i) {
                m_data[i]->~T();
            }
        }
        m_size = k;
    }

    void resize(std::size_t k, T &&copy) {
        if (k > m_size) {
            T temp(std::move(copy));
            reserve(k);
            for (std::size_t i = m_size; i < k; ++i) {
                if (k - m_size == 1) {
                    new (m_data[i]) T(std::move(temp));
                } else {
                    new (m_data[i]) T(temp);
                }
            }
        } else {
            for (std::size_t i = k; i < m_size; ++i) {
                m_data[i]->~T();
            }
        }
        m_size = k;
    }

    void pop_back() VECTOR_NOEXCEPT {
        m_data[m_size - 1]->~T();
        --m_size;
    }

    void clear() VECTOR_NOEXCEPT {
        for (std::size_t i = 0; i < m_size; ++i) {
            m_data[i]->~T();
        }
        m_size = 0;
    }

    [[nodiscard]] bool empty() const VECTOR_NOEXCEPT {
        return m_size == 0;
    }

    [[nodiscard]] std::size_t size() const VECTOR_NOEXCEPT {
        return m_size;
    }

    [[nodiscard]] std::size_t capacity() const VECTOR_NOEXCEPT {
        return m_data.m_capacity;
    }

    ~vector() VECTOR_NOEXCEPT {
        clear();
    }
};

}  // namespace lab_vector_naive
