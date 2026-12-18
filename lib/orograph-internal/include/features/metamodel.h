#ifndef OROGRAPH_METAMODEL_H
#define OROGRAPH_METAMODEL_H

#include "formatters.h"
#include "observation.h"
#include "platform.h"
#include "sample.h"
#include "variant.h"

namespace orograph::features {
class Metamodel {
  public:
    struct FeatureSet {
        f64 linear_r2;
        f64 linear_bias;
        f64 quadratic_r2;
        f64 quadratic_bias;
        f64 cubic_r2;
        f64 cubic_bias;
    };
    enum Error { NotEnoughObservations };
    using Output = result<FeatureSet, Error>;

    Output evaluate(const PointCloud& cloud, const ObjectiveValues& ys);

    explicit Metamodel(bool adjusted = false);

  private:
    bool _adjusted;
    Eigen::LDLT<Eigen::MatrixXd, Eigen::Upper> _decomposition;
    Eigen::MatrixXd _design;

    Eigen::MatrixXd& build_design_matrix(const RowMatrix& xs, u32 degree);
};
} // namespace orograph::features

DEBUG_FMT(orograph::features::Metamodel::FeatureSet) {
    return ctx.name("Metamodel::FeatureSet")
        .field("linear_r2", value.linear_r2)
        .field("linear_bias", value.linear_bias)
        .field("quadratic_r2", value.quadratic_r2)
        .field("quadratic_bias", value.quadratic_bias)
        .field("cubic_r2", value.cubic_r2)
        .field("cubic_bias", value.cubic_bias);
}

#endif // OROGRAPH_METAMODEL_H
