#pragma once
#include "LinAlgebra.hpp"
#include "Quat.hpp"
#include <cstddef>
#include <initializer_list>

// Four homogeneous components, backed by the Lab 1 Vector.
class Vec4 {
public:
    Vec4(double x = 0, double y = 0, double z = 0, double w = 0);
    // Copy a generic vector with exactly four components.
    explicit Vec4(const Vector& vector);
    Vec4(const Vec4&) = default;
    Vec4& operator=(const Vec4&) = default;

    // Zero-based component access. Invalid indices throw std::out_of_range.
    double& operator[](std::size_t index);
    double operator[](std::size_t index) const;
    const Vector& Algebra() const noexcept;

private:
    Vector vector_;
};

// A fixed 4x4 Lab 1 Matrix, stored row-major and acting on column vectors.
class Matrix4x4 {
public:
    // Supplied in helpers/Homogeneous.cpp. The default matrix is zero.
    Matrix4x4();
    Matrix4x4(std::initializer_list<double> values);
    // Copy a generic matrix with shape 4x4 and exactly sixteen entries.
    explicit Matrix4x4(const Matrix& matrix);
    Matrix4x4(const Matrix4x4&) = default;
    Matrix4x4& operator=(const Matrix4x4&) = default;

    const Matrix& Algebra() const noexcept;
    static Matrix4x4 Identity();
    // Zero-based entry access. Invalid indices throw std::out_of_range.
    double& At(std::size_t row, std::size_t col);
    double At(std::size_t row, std::size_t col) const;
    Matrix4x4 Multiply(const Matrix4x4& other) const;
    Vec4 Multiply(const Vec4& vector) const;

    // Implement the methods below in Matrix4x4.cpp. The storage and products above are supplied.
    //
    // True for finite matrices with last row (0, 0, 0, 1) within Tolerance.
    bool IsAffine() const;
    // Multiply (p, 1), then divide by w. Reject non-finite or near-zero w.
    Vec3 TransformPoint(const Vec3& p) const;
    // Apply the top-left 3x3 block to a direction vector.
    Vec3 TransformVector(const Vec3& v) const;
    static Matrix4x4 Translate(const Vec3& t);
    static Matrix4x4 Scale(const Vec3& s);
    static Matrix4x4 Rotate(const Matrix3x3& R);
    static Matrix4x4 Rotate(const Quat& q);
    // Compose T * R * S. With column vectors, scale is applied first.
    static Matrix4x4 FromTRS(const Vec3& t, const Matrix3x3& R, const Vec3& s);
    static Matrix4x4 FromTRS(const Vec3& t, const Quat& q, const Vec3& s);

    // TR requires a proper rotation. TRS also permits nonzero signed scale, without shear.
    Matrix4x4 InverseTR() const;
    Matrix4x4 InverseTRS() const;

    // Read components from an affine matrix. Decomposed reflections put the sign in scale X.
    Vec3 GetTranslation() const;
    Matrix3x3 GetRotation() const;
    Quat GetRotationQuat() const;
    Vec3 GetScale() const;
    Matrix3x3 GetRotationScale() const;
    // Replace the named component. SetTRS replaces the entire matrix.
    void SetTranslation(const Vec3& t);
    void SetRotation(const Matrix3x3& R);
    void SetRotation(const Quat& q);
    void SetScale(const Vec3& s);
    void SetRotationScale(const Matrix3x3& RS);
    void SetTRS(const Vec3& t, const Matrix3x3& R, const Vec3& s);
    void SetTRS(const Vec3& t, const Quat& q, const Vec3& s);
private:
    Matrix matrix_;
};

// Products delegate to Lab 1 through the fixed-size interfaces.
Matrix4x4 operator*(const Matrix4x4& left, const Matrix4x4& right);
Vec4 operator*(const Matrix4x4& matrix, const Vec4& vector);
