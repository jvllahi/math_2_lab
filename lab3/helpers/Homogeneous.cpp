#include "Matrix4x4.hpp"

#include <stdexcept>

Vec4::Vec4(double x, double y, double z, double w) : vector_{x, y, z, w} {}

Vec4::Vec4(const Vector& vector) : vector_(vector) {
    if (vector.size() != 4) throw std::invalid_argument("Vec4 requires four components");
}

double& Vec4::operator[](std::size_t index) {
    if (index >= 4) throw std::out_of_range("Vector index out of range");
    return vector_[index];
}

double Vec4::operator[](std::size_t index) const {
    if (index >= 4) throw std::out_of_range("Vector index out of range");
    return vector_[index];
}

const Vector& Vec4::Algebra() const noexcept {
    return vector_;
}

Matrix4x4::Matrix4x4() : matrix_(4, 4) {}

Matrix4x4::Matrix4x4(std::initializer_list<double> values) : matrix_(4, 4) {
    if (values.size() != 16) throw std::invalid_argument("Matrix4x4 requires sixteen entries");
    matrix_.values = Vector(values);
}

Matrix4x4::Matrix4x4(const Matrix& matrix) : matrix_(matrix) {
    if (matrix.rows != 4 || matrix.cols != 4 || matrix.values.size() != 16)
        throw std::invalid_argument("Matrix4x4 requires a 4x4 matrix");
}

const Matrix& Matrix4x4::Algebra() const noexcept {
    return matrix_;
}

Matrix4x4 Matrix4x4::Identity() {
    return Matrix4x4(Matrix::identity(4));
}

double& Matrix4x4::At(std::size_t row, std::size_t col) {
    return matrix_(row, col);
}

double Matrix4x4::At(std::size_t row, std::size_t col) const {
    return matrix_(row, col);
}

Matrix4x4 Matrix4x4::Multiply(const Matrix4x4& other) const {
    return Matrix4x4(Algebra() * other.Algebra());
}

Vec4 Matrix4x4::Multiply(const Vec4& vector) const {
    return Vec4(Algebra() * vector.Algebra());
}

Matrix4x4 operator*(const Matrix4x4& left, const Matrix4x4& right) {
    return left.Multiply(right);
}

Vec4 operator*(const Matrix4x4& matrix, const Vec4& vector) {
    return matrix.Multiply(vector);
}
