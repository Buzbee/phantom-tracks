// Work done on a thread of its own, its result taken by the thread that asked when it is there. For reading files: the
// thread that draws is the game's, and a disk that answers late must not stop the picture and the sound.
#pragma once

#include <chrono>
#include <future>
#include <utility>

namespace ntr {

template <class T>
class Background {
public:
    bool busy() const { return result_.valid(); }
    // Starts `work` (a function returning a T; it must hold copies of what it uses). Not while busy().
    template <class F>
    void start(F&& work) { result_ = std::async(std::launch::async, std::forward<F>(work)); }
    // The result, once: false while there is none yet.
    bool take(T& out) {
        if (!result_.valid() || result_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
        out = result_.get();
        return true;
    }

private:
    std::future<T> result_;
};

}  // namespace ntr
