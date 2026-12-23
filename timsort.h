#ifndef TIMSORT_H
#define TIMSORT_H

#include "containers.h"
#include <cstddef>
#include <utility>

// ============================================================================
// Устойчивая адаптивная сортировка Timsort:
//   1) вычисление minrun в диапазоне [32..64];
//   2) выделение естественных упорядоченных подпоследовательностей (run);
//   3) расширение коротких run бинарной сортировкой вставками;
//   4) поддержание инвариантов стека run'ов (Z > Y + X, Y > X, контроль W);
//   5) слияние с отсечением границ и адаптивным режимом галопа (galloping).
// ============================================================================
namespace detail {

struct RunBounds {
    std::size_t start;
    std::size_t length;
};

template <typename T, typename Compare>
class TimSorter {
public:
    TimSorter(DynamicArray<T>& arr, Compare comp)
        : arr_(arr), comp_(comp), minGallop_(DEFAULT_MIN_GALLOP) {}

    void sort() {
        const std::size_t n = arr_.size();
        if (n < 2) {
            return;
        }

        const std::size_t minRun = computeMinRun(n);
        std::size_t pos = 0;
        std::size_t remaining = n;

        while (remaining > 0) {
            std::size_t runLen = findNaturalRun(pos, n);

            // Короткий run достраиваем до minRun бинарными вставками
            if (runLen < minRun) {
                const std::size_t target = remaining < minRun ? remaining : minRun;
                binaryInsertionSort(pos, pos + target, pos + runLen);
                runLen = target;
            }

            RunBounds span = {pos, runLen};
            runs_.push_back(span);
            collapseStack();

            pos += runLen;
            remaining -= runLen;
        }

        forceCollapseStack();
    }

    // Расчёт minrun: старшие 6 бит длины + 1, если среди отброшенных бит была 1
    static std::size_t computeMinRun(std::size_t n) {
        std::size_t flag = 0;
        while (n >= 64) {
            flag |= (n & 1u);
            n >>= 1;
        }
        return n + flag;
    }

private:
    static const std::size_t DEFAULT_MIN_GALLOP = 7;

    // Разворот диапазона [lo, hi) на месте
    void reverseSlice(std::size_t lo, std::size_t hi) {
        if (hi <= lo + 1) {
            return;
        }
        std::size_t left = lo;
        std::size_t right = hi - 1;
        while (left < right) {
            std::swap(arr_[left], arr_[right]);
            ++left;
            --right;
        }
    }

    // Поиск естественного run'а начиная с lo; строго убывающий разворачивается
    std::size_t findNaturalRun(std::size_t lo, std::size_t hi) {
        std::size_t cur = lo + 1;
        if (cur >= hi) {
            return 1;
        }

        if (comp_(arr_[cur], arr_[lo])) {
            // Строго убывающий участок — разворот не нарушает устойчивость
            ++cur;
            while (cur < hi && comp_(arr_[cur], arr_[cur - 1])) {
                ++cur;
            }
            reverseSlice(lo, cur);
        } else {
            // Неубывающий участок
            ++cur;
            while (cur < hi && !comp_(arr_[cur], arr_[cur - 1])) {
                ++cur;
            }
        }
        return cur - lo;
    }

    // Бинарная сортировка вставками на [lo, hi), причём [lo, sortedEnd) уже упорядочен
    void binaryInsertionSort(std::size_t lo, std::size_t hi, std::size_t sortedEnd) {
        if (sortedEnd == lo) {
            ++sortedEnd;
        }
        for (std::size_t i = sortedEnd; i < hi; ++i) {
            T pivot = std::move(arr_[i]);

            // Ищем первую позицию, где элемент строго больше pivot (для устойчивости)
            std::size_t left = lo;
            std::size_t right = i;
            while (left < right) {
                const std::size_t mid = left + (right - left) / 2;
                if (comp_(pivot, arr_[mid])) {
                    right = mid;
                } else {
                    left = mid + 1;
                }
            }

            for (std::size_t j = i; j > left; --j) {
                arr_[j] = std::move(arr_[j - 1]);
            }
            arr_[left] = std::move(pivot);
        }
    }

    // Экспоненциальный + бинарный поиск: число элементов < key в data[base .. base+len)
    std::size_t gallopLeft(const T& key, const DynamicArray<T>& data,
                           std::size_t base, std::size_t len, std::size_t hint) const {
        std::ptrdiff_t prevOfs = 0;
        std::ptrdiff_t ofs = 1;
        const std::ptrdiff_t sBase = static_cast<std::ptrdiff_t>(base);
        const std::ptrdiff_t sLen = static_cast<std::ptrdiff_t>(len);
        const std::ptrdiff_t sHint = static_cast<std::ptrdiff_t>(hint);

        if (comp_(data[static_cast<std::size_t>(sBase + sHint)], key)) {
            const std::ptrdiff_t maxOfs = sLen - sHint;
            while (ofs < maxOfs && comp_(data[static_cast<std::size_t>(sBase + sHint + ofs)], key)) {
                prevOfs = ofs;
                ofs = (ofs << 1) + 1;
                if (ofs <= 0) ofs = maxOfs;
            }
            if (ofs > maxOfs) {
                ofs = maxOfs;
            }
            prevOfs += sHint;
            ofs += sHint;
        } else {
            const std::ptrdiff_t maxOfs = sHint + 1;
            while (ofs < maxOfs && !comp_(data[static_cast<std::size_t>(sBase + sHint - ofs)], key)) {
                prevOfs = ofs;
                ofs = (ofs << 1) + 1;
                if (ofs <= 0) ofs = maxOfs;
            }
            if (ofs > maxOfs) {
                ofs = maxOfs;
            }
            const std::ptrdiff_t tmp = prevOfs;
            prevOfs = sHint - ofs;
            ofs = sHint - tmp;
        }

        // Инвариант: data[base + prevOfs] < key <= data[base + ofs]
        ++prevOfs;
        while (prevOfs < ofs) {
            const std::ptrdiff_t mid = prevOfs + (ofs - prevOfs) / 2;
            if (comp_(data[static_cast<std::size_t>(sBase + mid)], key)) {
                prevOfs = mid + 1;
            } else {
                ofs = mid;
            }
        }
        return static_cast<std::size_t>(ofs);
    }

    // Экспоненциальный + бинарный поиск: число элементов <= key в data[base .. base+len)
    std::size_t gallopRight(const T& key, const DynamicArray<T>& data,
                            std::size_t base, std::size_t len, std::size_t hint) const {
        std::ptrdiff_t prevOfs = 0;
        std::ptrdiff_t ofs = 1;
        const std::ptrdiff_t sBase = static_cast<std::ptrdiff_t>(base);
        const std::ptrdiff_t sLen = static_cast<std::ptrdiff_t>(len);
        const std::ptrdiff_t sHint = static_cast<std::ptrdiff_t>(hint);

        if (comp_(key, data[static_cast<std::size_t>(sBase + sHint)])) {
            const std::ptrdiff_t maxOfs = sHint + 1;
            while (ofs < maxOfs && comp_(key, data[static_cast<std::size_t>(sBase + sHint - ofs)])) {
                prevOfs = ofs;
                ofs = (ofs << 1) + 1;
                if (ofs <= 0) ofs = maxOfs;
            }
            if (ofs > maxOfs) {
                ofs = maxOfs;
            }
            const std::ptrdiff_t tmp = prevOfs;
            prevOfs = sHint - ofs;
            ofs = sHint - tmp;
        } else {
            const std::ptrdiff_t maxOfs = sLen - sHint;
            while (ofs < maxOfs && !comp_(key, data[static_cast<std::size_t>(sBase + sHint + ofs)])) {
                prevOfs = ofs;
                ofs = (ofs << 1) + 1;
                if (ofs <= 0) ofs = maxOfs;
            }
            if (ofs > maxOfs) {
                ofs = maxOfs;
            }
            prevOfs += sHint;
            ofs += sHint;
        }

        // Инвариант: data[base + prevOfs] <= key < data[base + ofs]
        ++prevOfs;
        while (prevOfs < ofs) {
            const std::ptrdiff_t mid = prevOfs + (ofs - prevOfs) / 2;
            if (comp_(key, data[static_cast<std::size_t>(sBase + mid)])) {
                ofs = mid;
            } else {
                prevOfs = mid + 1;
            }
        }
        return static_cast<std::size_t>(ofs);
    }

    static void moveBlock(DynamicArray<T>& src, std::size_t srcPos,
                          DynamicArray<T>& dst, std::size_t dstPos,
                          std::size_t count) {
        if (&src == &dst && dstPos > srcPos) {
            for (std::size_t i = count; i > 0; --i) {
                dst[dstPos + i - 1] = std::move(src[srcPos + i - 1]);
            }
        } else {
            for (std::size_t i = 0; i < count; ++i) {
                dst[dstPos + i] = std::move(src[srcPos + i]);
            }
        }
    }

    // Проверка инвариантов стека (включая проверку 4-го сверху run'а)
    void collapseStack() {
        while (runs_.size() > 1) {
            std::size_t n = runs_.size() - 2; // Y = runs_[n], X = runs_[n+1]
            const bool ruleZ = (n > 0) &&
                (runs_[n - 1].length <= runs_[n].length + runs_[n + 1].length);
            const bool ruleW = (n > 1) &&
                (runs_[n - 2].length <= runs_[n - 1].length + runs_[n].length);

            if (ruleZ || ruleW) {
                if (runs_[n - 1].length < runs_[n + 1].length) {
                    --n;
                }
                mergeAt(n);
            } else if (runs_[n].length <= runs_[n + 1].length) {
                mergeAt(n);
            } else {
                break;
            }
        }
    }

    void forceCollapseStack() {
        while (runs_.size() > 1) {
            std::size_t n = runs_.size() - 2;
            if (n > 0 && runs_[n - 1].length < runs_[n + 1].length) {
                --n;
            }
            mergeAt(n);
        }
    }

    void mergeAt(std::size_t idx) {
        std::size_t base1 = runs_[idx].start;
        std::size_t len1 = runs_[idx].length;
        const std::size_t base2 = runs_[idx + 1].start;
        std::size_t len2 = runs_[idx + 1].length;

        runs_[idx].length = len1 + len2;
        if (idx + 3 == runs_.size()) {
            runs_[idx + 1] = runs_[idx + 2];
        }
        runs_.pop_back();

        // Отбрасываем префикс первого run'а, который уже <= начала второго
        const std::size_t skipLeft = gallopRight(arr_[base2], arr_, base1, len1, 0);
        base1 += skipLeft;
        len1 -= skipLeft;
        if (len1 == 0) {
            return;
        }

        // Отбрасываем суффикс второго run'а, который уже >= конца первого
        len2 = gallopLeft(arr_[base1 + len1 - 1], arr_, base2, len2, len2 - 1);
        if (len2 == 0) {
            return;
        }

        // Копируем во временный буфер меньший из двух участков
        if (len1 <= len2) {
            mergeLow(base1, len1, base2, len2);
        } else {
            mergeHigh(base1, len1, base2, len2);
        }
    }

    // Слияние слева направо (len1 <= len2), в буфер уходит левый участок
    void mergeLow(std::size_t base1, std::size_t len1,
                  std::size_t base2, std::size_t len2) {
        buffer_.clear();
        buffer_.reserve(len1);
        for (std::size_t i = 0; i < len1; ++i) {
            buffer_.push_back(std::move(arr_[base1 + i]));
        }

        std::size_t i1 = 0;
        std::size_t i2 = base2;
        std::size_t out = base1;

        // Первый элемент второго run'а гарантированно меньше первого элемента буфера
        arr_[out++] = std::move(arr_[i2++]);
        if (--len2 == 0) {
            moveBlock(buffer_, i1, arr_, out, len1);
            return;
        }
        if (len1 == 1) {
            moveBlock(arr_, i2, arr_, out, len2);
            arr_[out + len2] = std::move(buffer_[i1]);
            return;
        }

        std::size_t minGallop = minGallop_;
        bool finished = false;

        while (!finished) {
            std::size_t wins1 = 0;
            std::size_t wins2 = 0;

            // Поэлементное слияние до срабатывания порога галопа
            while (true) {
                if (comp_(arr_[i2], buffer_[i1])) {
                    arr_[out++] = std::move(arr_[i2++]);
                    ++wins2;
                    wins1 = 0;
                    if (--len2 == 0) { finished = true; break; }
                } else {
                    arr_[out++] = std::move(buffer_[i1++]);
                    ++wins1;
                    wins2 = 0;
                    if (--len1 == 1) { finished = true; break; }
                }
                if ((wins1 | wins2) >= minGallop) {
                    break;
                }
            }
            if (finished) {
                break;
            }

            // Режим галопа: копируем блоки элементов целиком
            while (true) {
                wins1 = gallopRight(arr_[i2], buffer_, i1, len1, 0);
                if (wins1 > 0) {
                    moveBlock(buffer_, i1, arr_, out, wins1);
                    out += wins1;
                    i1 += wins1;
                    len1 -= wins1;
                    if (len1 <= 1) { finished = true; break; }
                }
                arr_[out++] = std::move(arr_[i2++]);
                if (--len2 == 0) { finished = true; break; }

                wins2 = gallopLeft(buffer_[i1], arr_, i2, len2, 0);
                if (wins2 > 0) {
                    moveBlock(arr_, i2, arr_, out, wins2);
                    out += wins2;
                    i2 += wins2;
                    len2 -= wins2;
                    if (len2 == 0) { finished = true; break; }
                }
                arr_[out++] = std::move(buffer_[i1++]);
                if (--len1 == 1) { finished = true; break; }

                if (minGallop > 1) {
                    --minGallop;
                }
                if (wins1 < DEFAULT_MIN_GALLOP && wins2 < DEFAULT_MIN_GALLOP) {
                    break;
                }
            }
            if (finished) {
                break;
            }
            minGallop += 2;
        }

        minGallop_ = (minGallop < 1) ? 1 : minGallop;

        if (len1 == 1) {
            moveBlock(arr_, i2, arr_, out, len2);
            arr_[out + len2] = std::move(buffer_[i1]);
        } else if (len1 > 1) {
            moveBlock(buffer_, i1, arr_, out, len1);
        }
    }

    // Слияние справа налево (len2 < len1), в буфер уходит правый участок
    void mergeHigh(std::size_t base1, std::size_t len1,
                   std::size_t base2, std::size_t len2) {
        buffer_.clear();
        buffer_.reserve(len2);
        for (std::size_t i = 0; i < len2; ++i) {
            buffer_.push_back(std::move(arr_[base2 + i]));
        }

        std::size_t i1 = base1 + len1 - 1;
        std::size_t i2 = len2 - 1;
        std::size_t out = base2 + len2 - 1;

        arr_[out--] = std::move(arr_[i1--]);
        if (--len1 == 0) {
            moveBlock(buffer_, 0, arr_, out + 1 - len2, len2);
            return;
        }
        if (len2 == 1) {
            out -= len1;
            i1 -= len1;
            moveBlock(arr_, i1 + 1, arr_, out + 1, len1);
            arr_[out] = std::move(buffer_[i2]);
            return;
        }

        std::size_t minGallop = minGallop_;
        bool finished = false;

        while (!finished) {
            std::size_t wins1 = 0;
            std::size_t wins2 = 0;

            while (true) {
                if (comp_(buffer_[i2], arr_[i1])) {
                    arr_[out--] = std::move(arr_[i1--]);
                    ++wins1;
                    wins2 = 0;
                    if (--len1 == 0) { finished = true; break; }
                } else {
                    arr_[out--] = std::move(buffer_[i2--]);
                    ++wins2;
                    wins1 = 0;
                    if (--len2 == 1) { finished = true; break; }
                }
                if ((wins1 | wins2) >= minGallop) {
                    break;
                }
            }
            if (finished) {
                break;
            }

            while (true) {
                wins1 = len1 - gallopRight(buffer_[i2], arr_, base1, len1, len1 - 1);
                if (wins1 > 0) {
                    out -= wins1;
                    i1 -= wins1;
                    len1 -= wins1;
                    moveBlock(arr_, i1 + 1, arr_, out + 1, wins1);
                    if (len1 == 0) { finished = true; break; }
                }
                arr_[out--] = std::move(buffer_[i2--]);
                if (--len2 == 1) { finished = true; break; }

                wins2 = len2 - gallopLeft(arr_[i1], buffer_, 0, len2, len2 - 1);
                if (wins2 > 0) {
                    out -= wins2;
                    i2 -= wins2;
                    len2 -= wins2;
                    moveBlock(buffer_, i2 + 1, arr_, out + 1, wins2);
                    if (len2 <= 1) { finished = true; break; }
                }
                arr_[out--] = std::move(arr_[i1--]);
                if (--len1 == 0) { finished = true; break; }

                if (minGallop > 1) {
                    --minGallop;
                }
                if (wins1 < DEFAULT_MIN_GALLOP && wins2 < DEFAULT_MIN_GALLOP) {
                    break;
                }
            }
            if (finished) {
                break;
            }
            minGallop += 2;
        }

        minGallop_ = (minGallop < 1) ? 1 : minGallop;

        if (len2 == 1) {
            out -= len1;
            i1 -= len1;
            moveBlock(arr_, i1 + 1, arr_, out + 1, len1);
            arr_[out] = std::move(buffer_[i2]);
        } else if (len2 > 1) {
            moveBlock(buffer_, 0, arr_, out + 1 - len2, len2);
        }
    }

    DynamicArray<T>& arr_;
    Compare comp_;
    DynamicArray<T> buffer_;
    DynamicArray<RunBounds> runs_;
    std::size_t minGallop_;
};

} // namespace detail

template <typename T, typename Compare>
void timsort(DynamicArray<T>& arr, Compare comp) {
    detail::TimSorter<T, Compare> sorter(arr, comp);
    sorter.sort();
}

#endif // TIMSORT_H
