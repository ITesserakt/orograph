#include "launcher.h"

#include "observation.h"

using namespace orograph;

static Eigen::Vector2d do_math_vec(const ConstVectorView& in) { return Eigen::Vector2d{in[0] + in[2], in[1] + in[3]}; }

static Eigen::VectorXd do_math(const ConstVectorView& in) {
    Eigen::VectorXd out{2};
    out << in[0] + in[2], in[1] + in[3];
    return out;
}

static void do_math_inplace(const ConstVectorView& in, VectorView out) {
    out[0] = in[0] + in[2];
    out[1] = in[1] + in[3];
}

TEST(multi_objective_observations_compiles) {
    const auto cloud = PointCloud::make_random_uniform(1001, 4, 0.0, 1.0);
    const auto observations1 = Observations::make_multi_objective(cloud, 2, do_math_vec);
    const auto observations2 = Observations::make_multi_objective(cloud, 2, do_math);
    const auto observations3 = Observations::make_multi_objective(cloud, 2, do_math_inplace);

    for (u32 sample = 0; sample < cloud.samples(); ++sample) {
        auto x = cloud.xs().row(sample);
        auto y = observations1.ys().row(sample);

        assert_eq(x[0] + x[2], y[0]);
        assert_eq(x[1] + x[3], y[1]);
    }

    assert_((observations1.ys() == observations2.ys()).all());
    assert_((observations2.ys() == observations3.ys()).all());
}
