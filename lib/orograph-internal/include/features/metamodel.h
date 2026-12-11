#ifndef OROGRAPH_METAMODEL_H
#define OROGRAPH_METAMODEL_H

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

        friend std::ostream& operator<<(std::ostream& os, const FeatureSet& obj);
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

#endif // OROGRAPH_METAMODEL_H
