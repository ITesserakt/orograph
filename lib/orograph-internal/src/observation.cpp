#include "observation.h"

namespace orograph {
void SingleObjectiveObserver::fill_next(VectorView row) {
    debug_assert_eq(row.size(), 1);
    row[0] = next();
}

u32 TargetFunctionObserver::size() const noexcept { return _samples; }

u32 TargetFunctionObserver::objectives() const noexcept { return _objectives; }

void TargetFunctionObserver::fill_next(const VectorView out_view) {
    debug_assert(_row_iterator);
    const ConstVectorView in_view{*_row_iterator++};
    _callable(in_view, out_view);
}

const Matrix& Observations::ys() const { return _ys; }

u32 Observations::samples() const noexcept { return _ys.rows(); }

u32 Observations::objectives() const noexcept { return _ys.cols(); }

ConstVectorView Observations::as_single_objective() const {
    debug_assert(objectives() == 1);
    return ConstVectorView{_ys.col(0)};
}

ConstVectorView Observations::objective(const u32 index) const {
    return ConstVectorView{_ys.col(index)};
}
} // namespace orograph
