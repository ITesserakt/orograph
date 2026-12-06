#ifndef OROGRAPH_OBSERVATION_H
#define OROGRAPH_OBSERVATION_H

#include <Eigen/Dense>

#include "better_assert.h"
#include "platform.h"
#include "sample.h"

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

    void fill_next(VectorView row) override {
        debug_assert_eq(row.size(), 1);
        row[0] = next();
    }
};

class TargetFunctionObserver : public Observer {
  public:
    [[nodiscard]] u32 size() const noexcept override { return _samples; }
    [[nodiscard]] u32 objectives() const noexcept override { return _objectives; }

    void fill_next(const VectorView out_view) override {
        const ConstVectorView in_view{*_row_iterator++};
        _callable(in_view, out_view);
    }

    template <typename F>
        requires std::is_invocable_r_v<f64, F, ConstVectorView>
    TargetFunctionObserver(const PointCloud& cloud, F callable)
        : _callable([callable](ConstVectorView in, VectorView out) {
              const auto result = callable(in);
              *out.begin() = result;
          }),
          _row_iterator(cloud.Xs.rowwise().begin()), _samples(cloud.samples()), _objectives(1) {}

  private:
    std::function<void(ConstVectorView, VectorView)> _callable;
    decltype(PointCloud::Xs.rowwise().begin()) _row_iterator;
    const u32 _samples;
    const u32 _objectives;
};

struct Observations {
    /// <summary>
    /// Matrix of observations from codomain space with shape (samples, objectives)
    /// </summary>
    const Matrix Ys;

    [[nodiscard]] u32 samples() const noexcept { return Ys.rows(); }
    [[nodiscard]] u32 objectives() const noexcept { return Ys.cols(); }

    [[nodiscard]] ConstVectorView as_single_objective() const noexcept {
        debug_assert(objectives() > 0);
        return ConstVectorView{Ys.col(0)};
    }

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

    template <typename F>
        requires std::is_invocable_r_v<f64, F, ConstVectorView>
    static Observations make_single_objective(const PointCloud& cloud, F callable) {
        TargetFunctionObserver observer{cloud, callable};
        return make(observer);
    }

  private:
    explicit Observations(Matrix ys) : Ys(std::move(ys)) {}
};
} // namespace orograph

#endif // OROGRAPH_OBSERVATION_H
