#include "Validation.hpp"

#include <gtest/gtest.h>
#include <limits>
#include <stdexcept>

namespace {

constexpr double Epsilon = 1e-10;
const Matrix3x3 quarterTurnZ{0, -1, 0, 1, 0, 0, 0, 0, 1};

void expectVector(const Vec3& actual, const Vec3& expected) {
    for (std::size_t i = 0; i < 3; ++i)
        EXPECT_NEAR(actual[i], expected[i], Epsilon) << "component " << i;
}

void expectMatrix(const Matrix4x4& actual, const Matrix4x4& expected) {
    for (std::size_t row = 0; row < 4; ++row) {
        for (std::size_t col = 0; col < 4; ++col)
            EXPECT_NEAR(actual.At(row, col), expected.At(row, col), Epsilon)
                << "row " << row << ", column " << col;
    }
}

void expectInverse(const Matrix4x4& original, const Matrix4x4& inverse) {
    expectMatrix(original.Multiply(inverse), Matrix4x4::Identity());
    expectMatrix(inverse.Multiply(original), Matrix4x4::Identity());
}

TEST(SuppliedGeometry, IdentityAndHomogeneousProductsWorkInEitherBuild) {
    Matrix4x4 matrix = Matrix4x4::Identity();
    matrix.At(0, 3) = 4.0;
    expectMatrix(matrix.Multiply(Matrix4x4::Identity()), matrix);
    const Vec4 point = matrix.Multiply(Vec4{1, 2, 3, 1});
    const Vec4 direction = matrix.Multiply(Vec4{1, 2, 3, 0});
    EXPECT_DOUBLE_EQ(point[0], 5.0);
    EXPECT_DOUBLE_EQ(point[3], 1.0);
    EXPECT_DOUBLE_EQ(direction[0], 1.0);
    EXPECT_DOUBLE_EQ(direction[3], 0.0);
}

TEST(SuppliedGeometry, WrapsLab1MatrixAndVectorWithFixedDimensions) {
    Matrix algebra = Matrix::identity(4);
    algebra(0, 0) = 2.0;
    algebra(0, 3) = 3.0;
    algebra(2, 1) = -1.0;
    const Vector coordinates{1, 2, 3, 1};
    const Matrix4x4 matrix(algebra);
    const Vec4 point(coordinates);
    const Vec4 actual = matrix * point;
    const Vector expected = matrix.Algebra() * point.Algebra();
    ASSERT_EQ(actual.Algebra().size(), 4u);
    for (std::size_t i = 0; i < 4; ++i)
        EXPECT_DOUBLE_EQ(actual[i], expected[i]);

    const Matrix4x4 composed = matrix * matrix;
    EXPECT_EQ(composed.Algebra().rows, 4u);
    EXPECT_EQ(composed.Algebra().cols, 4u);
    expectMatrix(composed, Matrix4x4(algebra * algebra));

    Matrix malformed(4, 4);
    malformed.values.resize(15);
    EXPECT_THROW((void)Matrix4x4(malformed), std::invalid_argument);
    EXPECT_THROW((Matrix4x4{1, 2, 3}), std::invalid_argument);
    EXPECT_THROW(Matrix4x4(Matrix(3, 4)), std::invalid_argument);
    EXPECT_THROW(Vec4(Vector(3)), std::invalid_argument);
    EXPECT_THROW(matrix.At(4, 0), std::out_of_range);
    EXPECT_THROW(point[4], std::out_of_range);
}

TEST(AffineTransform, ChecksLastRowAndFiniteness) {
    Matrix4x4 matrix = Matrix4x4::Identity();
    EXPECT_TRUE(matrix.IsAffine());
    matrix.At(3, 0) = Tolerance / 2;
    EXPECT_TRUE(matrix.IsAffine());
    matrix.At(3, 0) = 2 * Tolerance;
    EXPECT_FALSE(matrix.IsAffine());
    matrix.At(3, 0) = 0.0;
    matrix.At(0, 0) = std::numeric_limits<double>::quiet_NaN();
    EXPECT_FALSE(matrix.IsAffine());
}

TEST(AffineTransform, AppliesPerspectiveDivideToPointsAndUsesLinearBlockForDirections) {
    const Matrix4x4 matrix{{2, 0, 0, 4,
                            0, 3, 0, 0,
                            0, 0, 4, -2,
                            1, 0, 0, 1}};
    expectVector(matrix.TransformPoint({1, 2, 3}), {3, 3, 5});
    expectVector(matrix.TransformVector({1, 2, 3}), {2, 6, 12});
    EXPECT_THROW(matrix.TransformPoint({-1, 2, 3}), std::invalid_argument);
}

TEST(AffineTransform, ComposesTranslationRotationAndScaleInColumnVectorOrder) {
    const Vec3 translation{3, 1, 0};
    const Vec3 scale{2, 3, 4};
    const Quat rotation{2, 0, 0, 2};
    const Matrix4x4 expected{{0, -3, 0, 3,
                              2, 0, 0, 1,
                              0, 0, 4, 0,
                              0, 0, 0, 1}};
    const Matrix4x4 fromMatrix = Matrix4x4::FromTRS(translation, quarterTurnZ, scale);
    expectMatrix(fromMatrix, expected);
    expectMatrix(Matrix4x4::FromTRS(translation, rotation, scale), expected);
    expectMatrix(Matrix4x4::Translate(translation).Multiply(Matrix4x4::Rotate(rotation))
                 .Multiply(Matrix4x4::Scale(scale)), expected);
    expectVector(fromMatrix.TransformPoint({1, 2, 3}), {-3, 3, 12});
    expectVector(fromMatrix.TransformVector({1, 2, 3}), {-6, 2, 12});
    EXPECT_THROW(Matrix4x4::Rotate(Quat{0, 0, 0, 0}), std::invalid_argument);
}

TEST(AffineTransform, InvertsRigidAndSignedNonuniformTransformsInBothOrders) {
    const Matrix4x4 rigid{{0, -1, 0, 3,
                           1, 0, 0, -4,
                           0, 0, 1, 5,
                           0, 0, 0, 1}};
    const Matrix4x4 scaled{{0, 3, 0, 3,
                            2, 0, 0, -4,
                            0, 0, 4, 5,
                            0, 0, 0, 1}};
    expectInverse(rigid, rigid.InverseTR());
    expectInverse(scaled, scaled.InverseTRS());
    EXPECT_THROW(scaled.InverseTR(), std::invalid_argument);
}

TEST(AffineTransform, RejectsIncompatibleInversesAndNonAffineGetters) {
    Matrix4x4 matrix = Matrix4x4::Identity();
    matrix.At(0, 1) = 0.5;
    EXPECT_THROW(matrix.InverseTR(), std::invalid_argument);
    EXPECT_THROW(matrix.InverseTRS(), std::invalid_argument);
    EXPECT_THROW(matrix.GetRotation(), std::invalid_argument);

    matrix.At(3, 0) = 0.25;
    EXPECT_THROW(matrix.InverseTRS(), std::invalid_argument);
    EXPECT_THROW(matrix.GetTranslation(), std::invalid_argument);
    EXPECT_THROW(matrix.GetRotationScale(), std::invalid_argument);
    EXPECT_THROW(matrix.GetScale(), std::invalid_argument);
}

TEST(AffineTransform, DecomposesReflectionsWithTheSignOnScaleX) {
    const Matrix4x4 matrix{{0, 3, 0, 4,
                            2, 0, 0, -1,
                            0, 0, 4, 2,
                            0, 0, 0, 1}};
    const Vec3 scale = matrix.GetScale();
    expectVector(scale, {-2, 3, 4});
    expectVector(matrix.GetTranslation(), {4, -1, 2});
    EXPECT_TRUE(matrix.GetRotation().IsRotation());
    expectMatrix(Matrix4x4::FromTRS(matrix.GetTranslation(), matrix.GetRotation(), scale), matrix);
    expectMatrix(Matrix4x4::FromTRS(matrix.GetTranslation(), matrix.GetRotationQuat(), scale), matrix);
}

TEST(AffineTransform, ReadsZeroScaleButRejectsSingularRotationAndInverse) {
    const Matrix4x4 singular{{2, 0, 0, 0,
                              0, 0, 0, 0,
                              0, 0, 4, 0,
                              0, 0, 0, 1}};
    expectVector(singular.GetScale(), {2, 0, 4});
    EXPECT_THROW(singular.GetRotation(), std::invalid_argument);
    EXPECT_THROW(singular.GetRotationQuat(), std::invalid_argument);
    EXPECT_THROW(singular.InverseTRS(), std::invalid_argument);
}

TEST(AffineTransform, ReportsUnrepresentableColumnLength) {
    Matrix4x4 matrix = Matrix4x4::Identity();
    matrix.At(0, 0) = std::numeric_limits<double>::max();
    matrix.At(1, 0) = std::numeric_limits<double>::max();
    EXPECT_TRUE(matrix.IsAffine());
    EXPECT_THROW(matrix.GetScale(), std::overflow_error);
}

TEST(AffineTransform, SettersPreserveOtherComponentsAndSetTRSReplacesTheMatrix) {
    Matrix4x4 matrix{{1, 0, 0, 2,
                      0, 1, 0, 3,
                      0, 0, 1, 4,
                      0.25, 0, 0, 1}};
    matrix.SetTranslation({7, 8, 9});
    matrix.SetRotationScale(quarterTurnZ);
    const Matrix4x4 expectedProjective{{0, -1, 0, 7,
                                        1, 0, 0, 8,
                                        0, 0, 1, 9,
                                        0.25, 0, 0, 1}};
    expectMatrix(matrix, expectedProjective);
    EXPECT_THROW(matrix.SetScale({1, 1, 1}), std::invalid_argument);
    expectMatrix(matrix, expectedProjective);

    matrix.SetTRS({3, 1, 0}, Matrix3x3::Identity(), {2, 3, 4});
    expectMatrix(matrix, Matrix4x4::Translate({3, 1, 0}).Multiply(Matrix4x4::Scale({2, 3, 4})));
    matrix.SetRotation(Quat{2, 0, 0, 2});
    expectMatrix(matrix, Matrix4x4::FromTRS({3, 1, 0}, quarterTurnZ, {2, 3, 4}));
    matrix.SetScale({0, 5, 6});
    expectMatrix(matrix, Matrix4x4::FromTRS({3, 1, 0}, quarterTurnZ, {0, 5, 6}));
    matrix.SetRotation(Matrix3x3::Identity());
    expectMatrix(matrix, Matrix4x4::FromTRS({3, 1, 0}, Matrix3x3::Identity(), {0, 5, 6}));
    matrix.SetTRS({1, 2, 3}, Quat{2, 0, 0, 2}, {2, 3, 4});
    expectMatrix(matrix, Matrix4x4::FromTRS({1, 2, 3}, quarterTurnZ, {2, 3, 4}));
}

TEST(Validation, AllBuiltInExamplesMatchTheAppContract) {
    for (int example = 0; example < 6; ++example) {
        const Input input = exampleInput(example);
        for (int operation = 0; operation < static_cast<int>(Task::Count); ++operation) {
            SCOPED_TRACE(::testing::Message() << "example " << example << ", operation " << operation);
            const Report report = runTask(static_cast<Task>(operation), input);
            ASSERT_TRUE(report.correct) << report.detail;
        }
    }
}

} // namespace
