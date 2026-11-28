// PriorityDispatchQueue.h - Unit IV: generic template class
#ifndef RELIEF_PRIORITY_QUEUE_H
#define RELIEF_PRIORITY_QUEUE_H

#include <algorithm>
#include <functional>
#include <vector>

#include "Exceptions.h"

namespace ReliefOps {

// Compare(a, b) must return true when a should be served before b
template <typename T, typename Compare = std::less<T> >
class PriorityDispatchQueue {
public:
    void push(const T& item) {
        items_.push_back(item);
        std::sort(items_.begin(), items_.end(), compare_);
    }

    const T& top() const {
        if (items_.empty()) throw ReliefException("Dispatch queue is empty");
        return items_.front();
    }

    T pop() {
        T first = top();
        items_.erase(items_.begin());
        return first;
    }

    bool empty() const { return items_.empty(); }
    std::size_t size() const { return items_.size(); }

    // Applies an action to every item in priority order
    template <typename Action>
    void forEach(Action action) const {
        std::for_each(items_.begin(), items_.end(), action);
    }

private:
    std::vector<T> items_;
    Compare compare_;
};

}  // namespace ReliefOps

#endif
