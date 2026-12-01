#include "Matrix4x4.hpp"

#include <stdexcept>

bool Matrix4x4::IsAffine() const {
    // TODO: IsAffine
    throw std::logic_error("Not yet implemented: IsAffine");
}

Vec3 Matrix4x4::TransformPoint(const Vec3&) const {
    // TODO: TransformPoint
    throw std::logic_error("Not yet implemented: TransformPoint");
}

Vec3 Matrix4x4::TransformVector(const Vec3&) const {
    // TODO: TransformVector
    throw std::logic_error("Not yet implemented: TransformVector");
}

Matrix4x4 Matrix4x4::Translate(const Vec3&) {
    // TODO: Translate
    throw std::logic_error("Not yet implemented: Translate");
}

Matrix4x4 Matrix4x4::Scale(const Vec3&) {
    // TODO: Scale
    throw std::logic_error("Not yet implemented: Scale");
}

Matrix4x4 Matrix4x4::Rotate(const Matrix3x3&) {
    // TODO: Rotate
    throw std::logic_error("Not yet implemented: Rotate");
}

Matrix4x4 Matrix4x4::Rotate(const Quat&) {
    // TODO: Rotate
    throw std::logic_error("Not yet implemented: Rotate");
}

Matrix4x4 Matrix4x4::FromTRS(const Vec3&, const Matrix3x3&, const Vec3&) {
    // TODO: FromTRS
    throw std::logic_error("Not yet implemented: FromTRS");
}

Matrix4x4 Matrix4x4::FromTRS(const Vec3&, const Quat&, const Vec3&) {
    // TODO: FromTRS
    throw std::logic_error("Not yet implemented: FromTRS");
}

Matrix4x4 Matrix4x4::InverseTR() const {
    // TODO: InverseTR
    throw std::logic_error("Not yet implemented: InverseTR");
}

Matrix4x4 Matrix4x4::InverseTRS() const {
    // TODO: InverseTRS
    throw std::logic_error("Not yet implemented: InverseTRS");
}

Vec3 Matrix4x4::GetTranslation() const {
    // TODO: GetTranslation
    throw std::logic_error("Not yet implemented: GetTranslation");
}

Matrix3x3 Matrix4x4::GetRotation() const {
    // TODO: GetRotation
    throw std::logic_error("Not yet implemented: GetRotation");
}

Quat Matrix4x4::GetRotationQuat() const {
    // TODO: GetRotationQuat
    throw std::logic_error("Not yet implemented: GetRotationQuat");
}

Vec3 Matrix4x4::GetScale() const {
    // TODO: GetScale
    throw std::logic_error("Not yet implemented: GetScale");
}

Matrix3x3 Matrix4x4::GetRotationScale() const {
    // TODO: GetRotationScale
    throw std::logic_error("Not yet implemented: GetRotationScale");
}

void Matrix4x4::SetTranslation(const Vec3&) {
    // TODO: SetTranslation
    throw std::logic_error("Not yet implemented: SetTranslation");
}

void Matrix4x4::SetRotation(const Matrix3x3&) {
    // TODO: SetRotation
    throw std::logic_error("Not yet implemented: SetRotation");
}

void Matrix4x4::SetRotation(const Quat&) {
    // TODO: SetRotation
    throw std::logic_error("Not yet implemented: SetRotation");
}

void Matrix4x4::SetScale(const Vec3&) {
    // TODO: SetScale
    throw std::logic_error("Not yet implemented: SetScale");
}

void Matrix4x4::SetRotationScale(const Matrix3x3&) {
    // TODO: SetRotationScale
    throw std::logic_error("Not yet implemented: SetRotationScale");
}

void Matrix4x4::SetTRS(const Vec3&, const Matrix3x3&, const Vec3&) {
    // TODO: SetTRS
    throw std::logic_error("Not yet implemented: SetTRS");
}

void Matrix4x4::SetTRS(const Vec3&, const Quat&, const Vec3&) {
    // TODO: SetTRS
    throw std::logic_error("Not yet implemented: SetTRS");
}
