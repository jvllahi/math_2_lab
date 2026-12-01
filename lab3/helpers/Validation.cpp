#include "Validation.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <type_traits>

namespace {

constexpr double ResultTolerance = 5e-6;

Matrix3x3 rotationInput(const Input& input) {
    const auto toRadians = [](double degrees) { return std::remainder(degrees, 360.0) * (Pi / 180); };
    return Matrix3x3::FromEulerZYX(toRadians(input.euler[0]), toRadians(input.euler[1]), toRadians(input.euler[2]));
}

Matrix4x4 translationMatrix(const Vec3& t) {
    return {{1, 0, 0, t[0], 0, 1, 0, t[1], 0, 0, 1, t[2], 0, 0, 0, 1}};
}

Matrix4x4 scaleMatrix(const Vec3& s) {
    return {{s[0], 0, 0, 0, 0, s[1], 0, 0, 0, 0, s[2], 0, 0, 0, 0, 1}};
}

Matrix4x4 rotationMatrix(const Matrix3x3& r) {
    return {{r.At(0, 0), r.At(0, 1), r.At(0, 2), 0,
             r.At(1, 0), r.At(1, 1), r.At(1, 2), 0,
             r.At(2, 0), r.At(2, 1), r.At(2, 2), 0,
             0, 0, 0, 1}};
}

Matrix4x4 referenceRotation(Task task, const Input& in) {
    return rotationMatrix(usesQuaternion(task) ? in.quaternion.ToMatrix3x3() : rotationInput(in));
}

bool affine(const Matrix4x4& a) {
    const Vector& entries = a.Algebra().values;
    for (std::size_t i = 0; i < entries.size(); ++i)
        if (!std::isfinite(entries[i])) return false;
    return std::abs(a.At(3, 0)) <= Tolerance && std::abs(a.At(3, 1)) <= Tolerance
        && std::abs(a.At(3, 2)) <= Tolerance && std::abs(a.At(3, 3) - 1) <= Tolerance;
}

void requireAffine(const Matrix4x4& a) {
    if (!affine(a)) throw std::invalid_argument("The matrix is not affine");
}

Matrix3x3 linearBlock(const Matrix4x4& a) {
    return {a.At(0, 0), a.At(0, 1), a.At(0, 2),
            a.At(1, 0), a.At(1, 1), a.At(1, 2),
            a.At(2, 0), a.At(2, 1), a.At(2, 2)};
}

Vec3 scaleOf(const Matrix3x3& linear) {
    Vec3 s;
    for (std::size_t col = 0; col < 3; ++col) {
        s[col] = Vec3{linear.At(0, col), linear.At(1, col), linear.At(2, col)}.Norm();
    }
    if (!isFinite(s)) throw std::overflow_error("The scale is not finite");
    if (s[0] != 0 && s[1] != 0 && s[2] != 0) {
        Matrix3x3 directions;
        for (std::size_t row = 0; row < 3; ++row)
            for (std::size_t col = 0; col < 3; ++col)
                directions.At(row, col) = linear.At(row, col) / s[col];
        if (directions.Det() < 0) s[0] = -s[0];
    }
    return s;
}

Matrix3x3 rotationOf(Matrix3x3 linear) {
    const auto s = scaleOf(linear);
    if (s[0] == 0 || s[1] == 0 || s[2] == 0)
        throw std::invalid_argument("The scale is singular");
    for (std::size_t row = 0; row < 3; ++row)
        for (std::size_t col = 0; col < 3; ++col)
            linear.At(row, col) /= s[col];
    if (!linear.IsRotation()) throw std::invalid_argument("The matrix is not a TRS transformation");
    return linear;
}

Matrix4x4 withBlock(Matrix4x4 a, const Matrix3x3& block) {
    for (std::size_t i = 0; i < 3; ++i)
        for (std::size_t j = 0; j < 3; ++j)
            a.At(i, j) = block.At(i, j);
    return a;
}

Result reference(Task task, const Input& in) {
    const auto& a = in.matrix;
    const auto linear = linearBlock(a);
    const Vec3 t{a.At(0, 3), a.At(1, 3), a.At(2, 3)};
    switch (task) {
    case Task::IsAffine: return affine(a);
    case Task::TransformPoint: {
        const Vec4 p = a * Vec4{in.point[0], in.point[1], in.point[2], 1};
        if (!std::isfinite(p[3]) || std::abs(p[3]) <= Tolerance)
            throw std::invalid_argument("The transformed point has a near-zero or non-finite w");
        return Vec3{p[0] / p[3], p[1] / p[3], p[2] / p[3]};
    }
    case Task::TransformVector: return linear.Multiply(in.vector);
    case Task::Translate: return translationMatrix(in.translation);
    case Task::Scale: return scaleMatrix(in.scale);
    case Task::RotateMatrix:
    case Task::RotateQuat: return referenceRotation(task, in);
    case Task::FromTRSMatrix:
    case Task::FromTRSQuat:
    case Task::SetTRSMatrix:
    case Task::SetTRSQuat:
        return translationMatrix(in.translation).Multiply(referenceRotation(task, in))
            .Multiply(scaleMatrix(in.scale));
    case Task::InverseTR:
        requireAffine(a);
        if (!linear.IsRotation()) throw std::invalid_argument("The matrix is not a rigid TR transformation");
        return Matrix4x4::Identity();
    case Task::InverseTRS:
        requireAffine(a);
        rotationOf(linear);
        return Matrix4x4::Identity();
    case Task::GetTranslation: requireAffine(a); return t;
    case Task::GetRotation: requireAffine(a); return rotationOf(linear);
    case Task::GetRotationQuat: requireAffine(a); return Quat::FromMatrix3x3(rotationOf(linear));
    case Task::GetScale: requireAffine(a); return scaleOf(linear);
    case Task::GetRotationScale: requireAffine(a); return linear;
    case Task::SetTranslation: {
        Matrix4x4 result = a;
        result.At(0, 3) = in.translation[0];
        result.At(1, 3) = in.translation[1];
        result.At(2, 3) = in.translation[2];
        return result;
    }
    case Task::SetRotationMatrix:
    case Task::SetRotationQuat:
        requireAffine(a);
        return withBlock(a, linearBlock(referenceRotation(task, in).Multiply(scaleMatrix(scaleOf(linear)))));
    case Task::SetScale:
        requireAffine(a);
        return withBlock(a, linearBlock(rotationMatrix(rotationOf(linear)).Multiply(scaleMatrix(in.scale))));
    case Task::SetRotationScale: return withBlock(a, in.rotationScale);
    case Task::Count: break;
    }
    throw std::logic_error("Unknown operation");
}

Result execute(Task task, const Input& in) {
    Matrix4x4 a = in.matrix;
    switch (task) {
    case Task::IsAffine: return a.IsAffine();
    case Task::TransformPoint: return a.TransformPoint(in.point);
    case Task::TransformVector: return a.TransformVector(in.vector);
    case Task::Translate: return Matrix4x4::Translate(in.translation);
    case Task::Scale: return Matrix4x4::Scale(in.scale);
    case Task::RotateMatrix: return Matrix4x4::Rotate(rotationInput(in));
    case Task::RotateQuat: return Matrix4x4::Rotate(in.quaternion);
    case Task::FromTRSMatrix: return Matrix4x4::FromTRS(in.translation, rotationInput(in), in.scale);
    case Task::FromTRSQuat: return Matrix4x4::FromTRS(in.translation, in.quaternion, in.scale);
    case Task::InverseTR: return a.InverseTR();
    case Task::InverseTRS: return a.InverseTRS();
    case Task::GetTranslation: return a.GetTranslation();
    case Task::GetRotation: return a.GetRotation();
    case Task::GetRotationQuat: return a.GetRotationQuat();
    case Task::GetScale: return a.GetScale();
    case Task::GetRotationScale: return a.GetRotationScale();
    case Task::SetTranslation: a.SetTranslation(in.translation); return a;
    case Task::SetRotationMatrix: a.SetRotation(rotationInput(in)); return a;
    case Task::SetRotationQuat: a.SetRotation(in.quaternion); return a;
    case Task::SetScale: a.SetScale(in.scale); return a;
    case Task::SetRotationScale: a.SetRotationScale(in.rotationScale); return a;
    case Task::SetTRSMatrix: a.SetTRS(in.translation, rotationInput(in), in.scale); return a;
    case Task::SetTRSQuat: a.SetTRS(in.translation, in.quaternion, in.scale); return a;
    case Task::Count: break;
    }
    throw std::logic_error("Unknown operation");
}

bool close(double actual, double expected) {
    return std::isfinite(actual) && std::isfinite(expected)
        && std::abs(actual - expected) <= ResultTolerance * std::max(1.0, std::abs(expected));
}

template <std::size_t N>
bool close(const double (&actual)[N], const double (&expected)[N]) {
    for (std::size_t i = 0; i < N; ++i)
        if (!close(actual[i], expected[i])) return false;
    return true;
}

bool close(const Matrix& actual, const Matrix& expected) {
    if (actual.rows != expected.rows || actual.cols != expected.cols
        || actual.values.size() != expected.values.size()) return false;
    for (std::size_t i = 0; i < actual.values.size(); ++i)
        if (!close(actual.values[i], expected.values[i])) return false;
    return true;
}

bool matches(const Result& result, const Result& reference) {
    return std::visit([&](const auto& actual) {
        using T = std::decay_t<decltype(actual)>;
        const auto& expected = std::get<T>(reference);
        if constexpr (std::is_same_v<T, bool>) return actual == expected;
        else if constexpr (std::is_same_v<T, Vec3>)
            return close(actual[0], expected[0]) && close(actual[1], expected[1])
                && close(actual[2], expected[2]);
        else if constexpr (std::is_same_v<T, Matrix3x3> || std::is_same_v<T, Matrix4x4>)
            return close(actual.Algebra(), expected.Algebra());
        else if constexpr (std::is_same_v<T, Quat>) {
            const double direct[] = {actual.s, actual.x, actual.y, actual.z};
            const double opposite[] = {-actual.s, -actual.x, -actual.y, -actual.z};
            const double target[] = {expected.s, expected.x, expected.y, expected.z};
            return close(direct, target) || close(opposite, target);
        } else return false;
    }, result);
}

}

Input exampleInput(int index) {
    Input in;
    const double halfAngleComponent = std::sqrt(0.5);
    in.quaternion = {halfAngleComponent, 0, 0, halfAngleComponent};
    if (index == 0) return in;
    if (index == 1) in.scale = {1, 1, 1};
    if (index == 3) in.scale[0] = -in.scale[0];
    if (index == 4) in.scale[1] = 0;
    const bool compoundRotation = index == 2 || index == 3;
    if (compoundRotation) in.euler = {35, -20, 15};
    const Matrix3x3 rotation = rotationInput(in);
    if (compoundRotation) in.quaternion = Quat::FromMatrix3x3(rotation);
    in.matrix = translationMatrix(in.translation).Multiply(rotationMatrix(rotation))
        .Multiply(scaleMatrix(in.scale));
    in.rotationScale = linearBlock(in.matrix);
    if (index == 5) in.matrix.At(3, 0) = 0.25;
    return in;
}

Report runTask(Task task, const Input& input) {
    Result expected;
    std::string invalid;
    try {
        expected = reference(task, input);
    } catch (const std::exception& error) {
        invalid = error.what();
    }

    Result actual;
    try {
        actual = execute(task, input);
    } catch (const std::invalid_argument& error) {
        return {{}, !invalid.empty(), error.what()};
    } catch (const std::logic_error& error) {
        return {{}, false, error.what()};
    } catch (const std::runtime_error& error) {
        return {{}, !invalid.empty(), error.what()};
    }
    if (!invalid.empty()) return {actual, false, "Invalid input. " + invalid};

    bool correct;
    if (task == Task::InverseTR || task == Task::InverseTRS) {
        const auto& inverse = std::get<Matrix4x4>(actual);
        const Matrix identity = Matrix::identity(4);
        correct = close((input.matrix * inverse).Algebra(), identity)
            && close((inverse * input.matrix).Algebra(), identity);
    } else {
        correct = matches(actual, expected);
    }
    return {actual, correct, correct ? "" : "The result differs from the reference value."};
}
