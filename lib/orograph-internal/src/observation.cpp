#include "observation.h"

namespace orograph {
void SingleObjectiveObserver::fill_next(VectorView row) {
    debug_assert_eq(row.size(), 1);
    row[0] = next();
}

u32 TargetFunctionObserver::size() const noexcept { return _samples; }

u32 TargetFunctionObserver::objectives() const noexcept { return _objectives; }

void TargetFunctionObserver::fill_next(const VectorView out_view) {
    debug_assert(_row_iterator != _row_iterator_sentinel);
    const ConstVectorView in_view{*_row_iterator++};
    _callable(in_view, out_view);
}

u32 ObjectiveValues::samples() const noexcept {
    return size();
}

const Matrix& Observations::ys() const { return _ys; }

u32 Observations::samples() const noexcept { return _ys.rows(); }

u32 Observations::objectives() const noexcept { return _ys.cols(); }

ObjectiveValues Observations::as_single_objective() const {
    assert_(objectives() == 1);
    return ObjectiveValues{_ys.col(0)};
}

ObjectiveValues Observations::objective(const u32 index) const {
    return ObjectiveValues{_ys.col(index)};
}
} // namespace orograph
