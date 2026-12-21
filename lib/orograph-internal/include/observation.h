#ifndef OROGRAPH_OBSERVATION_H
#define OROGRAPH_OBSERVATION_H

#include "platform.h"
#include "sample.h"
#include "utils/better_assert.h"

namespace orograph {
struct Observer {
    [[nodiscard]] virtual u32 size() const noexcept = 0;
    [[nodiscard]] virtual u32 objectives() const noexcept = 0;
    virtual void fill_next(VectorView row) = 0;
    virtual ~Observer() = default;
};

struct SingleObjectiveObserver : Observer {
    [[nodiscard]] u32 objectives() const noexcept final { return 1; }
    virtual f64 next() = 0;
    void fill_next(VectorView row) override;
};

template <typename F>
concept SingleObjectiveCallable = std::is_invocable_r_v<f64, F, const ConstVectorView&>;

template <typename F>
concept MultiObjectiveCallable = requires {
    { std::declval<std::invoke_result_t<F, const ConstVectorView&>>().size() } -> std::convertible_to<u32>;
} && std::invocable<F, const ConstVectorView&>;

class TargetFunctionObserver : public Observer {
  public:
    [[nodiscard]] u32 size() const noexcept override;
    [[nodiscard]] u32 objectives() const noexcept override;
    void fill_next(VectorView out_view) override;

    template <SingleObjectiveCallable F>
    TargetFunctionObserver(const PointCloud& cloud, F callable)
        : _callable([callable](const ConstVectorView& in, VectorView out) mutable {
              debug_assert(out.size() == 1);
              const auto result = callable(in);
              *out.begin() = result;
          }),
          _row_iterator(cloud.xs().rowwise().begin()), _row_iterator_sentinel(cloud.xs().rowwise().end()),
          _samples(cloud.samples()), _objectives(1) {}

    template <MultiObjectiveCallable F>
    TargetFunctionObserver(const PointCloud& cloud, const u32 objectives, F callable)
        : _callable([callable, objectives](const ConstVectorView& in, VectorView out) mutable {
              auto&& result = callable(in);
              debug_assert(result.size() == objectives);
              out = result;
          }),
          _row_iterator(cloud.xs().rowwise().begin()), _row_iterator_sentinel(cloud.xs().rowwise().end()),
          _samples(cloud.samples()), _objectives(objectives) {}

    template <typename F>
        requires std::is_invocable_r_v<void, F, const ConstVectorView&, VectorView>
    TargetFunctionObserver(const PointCloud& cloud, const u32 objectives, F callable)
        : _callable(callable), _row_iterator(cloud.xs().rowwise().begin()),
          _row_iterator_sentinel(cloud.xs().rowwise().end()), _samples(cloud.samples()), _objectives(objectives) {}

  private:
    std::function<void(const ConstVectorView&, VectorView)> _callable;
    decltype(std::declval<PointCloud>().xs().rowwise().begin()) _row_iterator;
    decltype(std::declval<PointCloud>().xs().rowwise().end()) _row_iterator_sentinel;
    const u32 _samples;
    const u32 _objectives;
};

struct ObjectiveValues : Eigen::Block<const Matrix, Eigen::Dynamic, 1, true> {
    explicit ObjectiveValues(const Block& objective) : Block(objective) {}

    [[nodiscard]] u32 samples() const noexcept;
};

class Observations {
  public:
    /// <summary>
    /// Matrix of observations from codomain space with shape (samples, objectives)
    /// </summary>
    [[nodiscard]] const Matrix& ys() const;

    Observations() = delete;
    Observations(const Observations& other) = delete;
    Observations(Observations&& other) noexcept = default;
    Observations& operator=(const Observations& other) = delete;
    Observations& operator=(Observations&& other) noexcept = delete;

    [[nodiscard]] u32 samples() const noexcept;
    [[nodiscard]] u32 objectives() const noexcept;

    [[nodiscard]] ObjectiveValues as_single_objective() const;
    [[nodiscard]] ObjectiveValues objective(u32 index) const;

    template <std::derived_from<Observer> O> static Observations make(O& observer) {
        Matrix ys;
        ys.resize(observer.size(), observer.objectives());

        if (observer.objectives() == 1) {
            for (u32 i = 0; i < observer.size(); ++i) {
                auto block = ys.block<1, 1>(i, 0);
                VectorView view{block};
                observer.fill_next(view);
            }
            return Observations{std::move(ys)};
        }

        Vector temporary;
        for (auto row : ys.rowwise()) {
            temporary.resizeLike(row);
            VectorView view{temporary};
            observer.fill_next(view);
            std::copy(temporary.begin(), temporary.end(), row.begin());
        }

        return Observations{std::move(ys)};
    }

    template <typename F> static Observations make_single_objective(const PointCloud& cloud, F callable) {
        TargetFunctionObserver observer{cloud, callable};
        return make(observer);
    }

    template <typename F>
    static Observations make_multi_objective(const PointCloud& cloud, const u32 dimensions, F callable) {
        TargetFunctionObserver observer{cloud, dimensions, callable};
        return make(observer);
    }

  private:
    Matrix _ys;
    explicit Observations(Matrix ys) : _ys(std::move(ys)) {}
};
} // namespace orograph

#endif // OROGRAPH_OBSERVATION_H
