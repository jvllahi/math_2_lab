#include "Scene.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>

namespace {
using namespace cube_project;

constexpr double tolerance = 1e-8;

void expectVec3(const Vec3& actual, double x, double y, double z) {
    EXPECT_NEAR(actual[0], x, tolerance);
    EXPECT_NEAR(actual[1], y, tolerance);
    EXPECT_NEAR(actual[2], z, tolerance);
}

void expectVec4(const Vec4& actual, double x, double y, double z, double w) {
    EXPECT_NEAR(actual[0], x, tolerance);
    EXPECT_NEAR(actual[1], y, tolerance);
    EXPECT_NEAR(actual[2], z, tolerance);
    EXPECT_NEAR(actual[3], w, tolerance);
}

// Test-only distance avoids depending on students' dot product for expected results.
double distanceSquared(const Vec4& a, const Vec4& b) {
    double sum = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        const double difference = a[i] - b[i];
        sum += difference * difference;
    }
    return sum;
}

TEST(Scene, SuppliedCubeHasTwelveUniqueEdgesOfLengthTwo) {
    const auto mesh = makeCube();
    ASSERT_EQ(mesh.vertices.size(), 8u);
    ASSERT_EQ(mesh.edges.size(), 12u);

    std::set<std::pair<std::size_t, std::size_t>> edges;
    for (const auto& [a, b] : mesh.edges) {
        ASSERT_LT(a, mesh.vertices.size());
        ASSERT_LT(b, mesh.vertices.size());
        EXPECT_TRUE(edges.emplace(std::min(a, b), std::max(a, b)).second);
        const Vec3& first = mesh.vertices[a];
        const Vec3& second = mesh.vertices[b];
        EXPECT_NEAR(distanceSquared({first[0], first[1], first[2], 1},
                                    {second[0], second[1], second[2], 1}), 4, tolerance);
    }
}

TEST(Motion, CenterFollowsTheCircle) {
    OrbitSettings settings;
    settings.radius = 3;
    settings.orbitPeriod = 8;
    const OrbitMotion motion{settings};
    expectVec3(motion.centerAt(0), 3, 0, 0);
    expectVec3(motion.centerAt(2), 0, 0, 3);
    expectVec3(motion.centerAt(4), -3, 0, 0);
    expectVec3(motion.centerAt(8), 3, 0, 0);
}

TEST(Motion, SpinUsesItsOwnPeriodAndAxis) {
    OrbitSettings settings;
    settings.spinPeriod = 8;
    settings.spinAxis = {0, 4, 0};
    const OrbitMotion motion{settings};
    const Quat rotation = motion.orientationAt(2);
    expectVec3(rotation.ToMatrix3x3() * Vec3{1, 0, 0}, 0, 0, -1);
}

TEST(Motion, SpinsAboutTheLocalCenterAndPreservesLengths) {
    OrbitSettings settings;
    settings.radius = 3;
    settings.orbitPeriod = 8;
    settings.spinPeriod = 8;
    settings.spinAxis = {0, 4, 0};
    const OrbitMotion motion{settings};
    const Matrix4x4 model = movingObject(motion, 2);
    expectVec4(model * Vec4{0, 0, 0, 1}, 0, 0, 3, 1);
    expectVec4(model * Vec4{1, 0, 0, 1}, 0, 0, 2, 1);
    expectVec4(model * Vec4{0, 1, 0, 0}, 0, 1, 0, 0);

    const auto mesh = makeCube();
    const Matrix4x4 tilted = movingObject(OrbitMotion{}, 1.23);
    for (const auto& [a, b] : mesh.edges) {
        const Vec3& first = mesh.vertices[a];
        const Vec3& second = mesh.vertices[b];
        EXPECT_NEAR(distanceSquared(tilted * Vec4{first[0], first[1], first[2], 1},
                                    tilted * Vec4{second[0], second[1], second[2], 1}), 4, tolerance);
    }
}

TEST(View, PlacesEyeAtOriginAndTargetOnNegativeZ) {
    Camera camera;
    camera.eye = {4, 2, -3};
    camera.target = {0, 2, -3};

    const Matrix4x4 view = viewMatrix(camera);
    expectVec4(view * Vec4{4, 2, -3, 1}, 0, 0, 0, 1);
    expectVec4(view * Vec4{0, 2, -3, 1}, 0, 0, -4, 1);
    expectVec4(view * Vec4{4, 3, -4, 1}, 1, 1, 0, 1);
}

TEST(Frustum, VerticalFovSetsHeightAndAspectSetsWidth) {
    Camera camera;
    camera.verticalFovRadians = Pi / 2;
    camera.nearDistance = 2;
    camera.farDistance = 18;

    const Frustum frustum = makeFrustum(camera, 2.0 / 3.0);
    EXPECT_NEAR(frustum.left, -3, tolerance);
    EXPECT_NEAR(frustum.right, 3, tolerance);
    EXPECT_NEAR(frustum.bottom, -2, tolerance);
    EXPECT_NEAR(frustum.top, 2, tolerance);
    EXPECT_DOUBLE_EQ(frustum.nearDistance, 2);
    EXPECT_DOUBLE_EQ(frustum.farDistance, 18);

    const Frustum wider = makeFrustum(camera, 0.5);
    EXPECT_NEAR(wider.right, 4, tolerance);
    EXPECT_NEAR(wider.top, frustum.top, tolerance);
    EXPECT_THROW(makeFrustum(camera, 0), std::invalid_argument);
}

TEST(Projection, MapsAsymmetricFrustumToOpenGLClipSpace) {
    const Matrix4x4 projection = perspectiveMatrix({-1, 3, -2, 1, 2, 10});
    // Clip w = 2 on the near plane and 10 on the far plane.
    expectVec4(projection * Vec4{-1, -2, -2, 1}, -2, -2, -2, 2);
    expectVec4(projection * Vec4{3, 1, -2, 1}, 2, 2, -2, 2);
    expectVec4(projection * Vec4{5, -2.5, -10, 1}, 0, 0, 10, 10);
    EXPECT_THROW(perspectiveMatrix({1, 1, -1, 1, 2, 10}), std::invalid_argument);
}

TEST(Projection, DividesByWAndRejectsUndefinedResults) {
    const auto ndc = toNdc({-2, 1, 2, 4});
    ASSERT_TRUE(ndc);
    expectVec3(*ndc, -0.5, 0.25, 0.5);
    EXPECT_FALSE(toNdc({1, 2, 3, 0}));
    EXPECT_FALSE(toNdc({1, 2, 3, 1e-13}));
    EXPECT_FALSE(toNdc({std::numeric_limits<double>::infinity(), 0, 0, 1}));
    EXPECT_FALSE(toNdc({1, 2, 3, std::numeric_limits<double>::quiet_NaN()}));
}

TEST(Pipeline, PreservesEveryStageInTheCorrectOrder) {
    const Transforms transforms{
        {1, 0, 0, 2, 0, 1, 0, 0, 0, 0, 1, -2, 0, 0, 0, 1},
        {0, -1, 0, 0, 1, 0, 0, 0, 0, 0, 1, -2, 0, 0, 0, 1},
        {0.5, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1.5, -2.5, 0, 0, -1, 0}
    };
    const auto vertex = transformVertex({1, 1, 0}, transforms);
    expectVec4(vertex.local, 1, 1, 0, 1);
    expectVec4(vertex.world, 3, 1, -2, 1);
    expectVec4(vertex.view, -1, 3, -4, 1);
    expectVec4(vertex.clip, -0.5, 3, 3.5, 4);
    ASSERT_TRUE(vertex.ndc);
    expectVec3(*vertex.ndc, -0.125, 0.75, 0.875);
}

TEST(Pipeline, DefaultSceneStaysVisibleOverAnOrbit) {
    const WireMesh mesh = makeCube();
    const OrbitMotion motion;
    for (int step = 0; step < 32; ++step) {
        SCOPED_TRACE(step);
        const auto frame = buildFrame(mesh, motion, Camera{}, step * 0.25, 1.0);
        ASSERT_EQ(frame.size(), mesh.vertices.size());
        for (const auto& vertex : frame) {
            EXPECT_GT(vertex.clip[3], 0);
            ASSERT_TRUE(vertex.ndc);
            for (std::size_t i = 0; i < 3; ++i) {
                EXPECT_LE(std::abs((*vertex.ndc)[i]), 1);
            }
        }
    }
}

TEST(Scene, UsesSuppliedGeometryAndMotion) {
    const WireMesh mesh{{{1, 0, 0}, {0, 0, 0}}, {{0, 1}}};
    struct TestMotion : Motion {
        Vec3 centerAt(double seconds) const override {
            return {seconds, -1, 0};
        }

        Quat orientationAt(double seconds) const override {
            const double halfAngle = seconds * Pi / 8;
            return {std::cos(halfAngle), 0, 0, std::sin(halfAngle)};
        }
    };

    const TestMotion motion;
    const auto frame = buildFrame(mesh, motion, Camera{}, 2, 1);
    ASSERT_EQ(frame.size(), 2u);
    expectVec4(frame[0].world, 2, 0, 0, 1);
    expectVec4(frame[1].world, 2, -1, 0, 1);
}

} // namespace
