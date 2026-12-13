// Timer.h - простой RAII-таймер на std::chrono + усреднение прогонов.
#ifndef KRUSKAL_TIMER_H
#define KRUSKAL_TIMER_H

#include <chrono>
#include <functional>

namespace kruskal {

    class Timer {
    public:
        using clock = std::chrono::steady_clock;

        Timer() noexcept : start_(clock::now()) {}
        void restart() noexcept { start_ = clock::now(); }

        // Миллисекунды с момента старта/перезапуска.
        double elapsedMs() const noexcept {
            const auto now = clock::now();
            return std::chrono::duration<double, std::milli>(now - start_).count();
        }

        // Замер одного вызова f() в миллисекундах.
        template <typename F>
        static double measure(F&& f) {
            const auto t0 = clock::now();
            f();
            const auto t1 = clock::now();
            return std::chrono::duration<double, std::milli>(t1 - t0).count();
        }

        // Усреднённый замер по repeat прогонам (для малых задач одиночный замер шумный).
        template <typename F>
        static double measureAvg(F&& f, int repeat) {
            if (repeat < 1) repeat = 1;
            double sum = 0.0;
            for (int i = 0; i < repeat; ++i) sum += measure(f);
            return sum / repeat;
        }

    private:
        clock::time_point start_;
    };

} // namespace kruskal

#endif // KRUSKAL_TIMER_H