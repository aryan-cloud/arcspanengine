#include "Arcspan/Scene/TransformHierarchy.h"
#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <array>
#include <random>
#include <utility>
#include <vector>

using namespace Arcspan::Math;
using namespace Arcspan::Scene;

namespace
{
    constexpr int stressSize = 10000;
    constexpr int referenceSlots = 48;
    constexpr int noParent = -1;

    struct ReferenceNode
    {
        TransformHandle handle;
        Transform local;
        int parent = noParent;
        bool alive = false;
    };

    using Reference = std::array<ReferenceNode, referenceSlots>;

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f;
    }

    Transform SampleTransform(std::mt19937& random)
    {
        const float x = Sample(random), y = Sample(random), z = Sample(random);
        const Vec3 position(x, y, z);
        const Quat rotation(Rot3::XYZ, x, y, z);
        const float reflection = (random() & 1u) != 0u ? -1.0f : 1.0f;
        return Transform(position, rotation, Vec3(reflection * (1.0f + 0.15f * x), 1.0f + 0.15f * y, 1.0f + 0.15f * z));
    }

    bool HasAncestor(const Reference& reference, int index, int ancestor)
    {
        while (index != noParent && index != ancestor)
            index = reference[static_cast<std::size_t>(index)].parent;
        return index == ancestor;
    }

    Mat4 RecomputeWorld(const Reference& reference, int index)
    {
        std::array<int, referenceSlots> ancestors{};
        std::size_t count = 0;
        for (int current = index; current != noParent; current = reference[static_cast<std::size_t>(current)].parent)
            ancestors.at(count++) = current;

        Mat4 world(Identity);
        while (count != 0)
        {
            const Transform& local = reference[static_cast<std::size_t>(ancestors[--count])].local;
            world = (Scale(local.scale) * local.rotation.toMatrix() * Trans(local.position)) * world;
        }
        return world;
    }
}

MATH_TEST(Hierarchy_DeepIterativeUpdateAndDestruction)
{
    TransformHierarchy hierarchy;
    const auto root = hierarchy.create(Transform(Vec3(1, 0, 0)));
    auto leaf = root;
    for (int i = 1; i < stressSize; ++i)
    {
        leaf = hierarchy.create(Transform(Vec3(1, 0, 0)), leaf);
        MATH_CHECK(hierarchy.isValid(leaf));
    }
    MATH_CHECK(hierarchy.size() == stressSize && hierarchy.isValid(root));
    Mat4 world;
    MATH_CHECK(hierarchy.tryGetWorldMatrix(leaf, world) && world.m12() == static_cast<float>(stressSize));
    MATH_CHECK(hierarchy.setLocalPosition(root, Vec3(3, 0, 0)));
    hierarchy.updateWorldMatrices();
    MATH_CHECK(hierarchy.tryGetWorldMatrix(leaf, world) && world.m12() == static_cast<float>(stressSize + 2));
    MATH_CHECK(!hierarchy.reparent(root, leaf, ReparentMode::KeepLocal));
    MATH_CHECK(hierarchy.destroySubtree(root));
    MATH_CHECK(hierarchy.size() == 0 && !hierarchy.isValid(leaf));
}

MATH_TEST(Hierarchy_WideTraversalAndReuse)
{
    TransformHierarchy hierarchy;
    hierarchy.reserve(stressSize + 1);
    std::vector<TransformHandle> previous;
    previous.reserve(stressSize);
    for (int iteration = 0; iteration < 3; ++iteration)
    {
        std::vector<TransformHandle> children;
        children.reserve(stressSize);
        const auto root = hierarchy.create();
        for (int i = 0; i < stressSize; ++i)
            children.push_back(hierarchy.create(Transform(Vec3(static_cast<float>(i), 0, 0)), root));
        MATH_CHECK(hierarchy.size() == stressSize + 1);
        for (const auto stale : previous)
            MATH_CHECK(!hierarchy.isValid(stale));
        hierarchy.updateWorldMatrices();
        for (int i = 0; i < 20; ++i)
            hierarchy.updateWorldMatrices();
        MATH_CHECK(hierarchy.setLocalPosition(root, Vec3(4, 0, 0)));
        MATH_CHECK(hierarchy.setLocalPosition(root, Vec3(5, 0, 0)));
        TransformHandle child;
        MATH_CHECK(hierarchy.tryGetFirstChild(root, child));
        int count = 0;
        while (child)
        {
            Mat4 world;
            MATH_CHECK(count < stressSize);
            MATH_CHECK(child == children[static_cast<std::size_t>(stressSize - 1 - count)]);
            MATH_CHECK(hierarchy.tryGetWorldMatrix(child, world));
            MATH_CHECK(world.m12() == static_cast<float>(stressSize - 1 - count + 5));
            MATH_CHECK(hierarchy.tryGetNextSibling(child, child));
            ++count;
        }
        MATH_CHECK(count == stressSize && hierarchy.destroySubtree(root));
        MATH_CHECK(hierarchy.size() == 0);
        previous = std::move(children);
    }
}

MATH_TEST(Hierarchy_IndependentRootsAndStorageGrowth)
{
    TransformHierarchy hierarchy;
    const auto first = hierarchy.create(Transform(Vec3(1, 2, 3)));
    std::vector<TransformHandle> roots;
    for (int i = 0; i < stressSize; ++i)
        roots.push_back(hierarchy.create(Transform(Vec3(0, 0, static_cast<float>(i)))));
    hierarchy.reserve(2 * stressSize);
    hierarchy.updateWorldMatrices();
    Mat4 world;
    MATH_CHECK(hierarchy.tryGetWorldMatrix(first, world) && world.isEqual(Trans(1, 2, 3), 0.0f));
    for (int i = 0; i < stressSize; ++i)
    {
        MATH_CHECK(hierarchy.tryGetWorldMatrix(roots[static_cast<std::size_t>(i)], world));
        MATH_CHECK(world.m14() == static_cast<float>(i));
    }
    hierarchy.clear();
    MATH_CHECK(hierarchy.size() == 0);
    for (const auto root : roots)
        MATH_CHECK(!hierarchy.isValid(root));
    MATH_CHECK(hierarchy.isValid(hierarchy.create()) && !hierarchy.isValid(first));
}

MATH_TEST(Hierarchy_RandomizedReference)
{
    TransformHierarchy hierarchy;
    Reference reference;
    std::vector<TransformHandle> destroyed;
    std::mt19937 random(0x68696572u);

    for (int operation = 0; operation < 10000; ++operation)
    {
        std::array<int, referenceSlots> active{}, free{};
        std::size_t activeCount = 0, freeCount = 0;
        for (int i = 0; i < referenceSlots; ++i)
        {
            if (reference[static_cast<std::size_t>(i)].alive)
                active[activeCount++] = i;
            else
                free[freeCount++] = i;
        }

        const auto choice = random() % 8u;
        if ((choice <= 3 && freeCount > 0) || activeCount == 0)
        {
            const auto index = static_cast<std::size_t>(free[random() % freeCount]);
            const int parent = activeCount == 0 || random() % 5u == 0u ? noParent : active[random() % activeCount];
            const Transform local = SampleTransform(random);
            const auto handle = hierarchy.create(local, parent == noParent
                ? TransformHandle{} : reference[static_cast<std::size_t>(parent)].handle);
            MATH_CHECK(hierarchy.isValid(handle));
            reference[index] = ReferenceNode{handle, local, parent, true};
        }
        else
        {
            const int index = active[random() % activeCount];
            ReferenceNode& node = reference[static_cast<std::size_t>(index)];
            if (choice <= 4)
            {
                node.local = SampleTransform(random);
                MATH_CHECK(hierarchy.setLocalTransform(node.handle, node.local));
            }
            else if (choice <= 6)
            {
                const int parent = random() % 4u == 0u ? noParent : active[random() % activeCount];
                const bool legal = parent == noParent || !HasAncestor(reference, parent, index);
                const auto handle = parent == noParent ? TransformHandle{} : reference[static_cast<std::size_t>(parent)].handle;
                MATH_CHECK(hierarchy.reparent(node.handle, handle, ReparentMode::KeepLocal) == legal);
                if (legal)
                    node.parent = parent;
            }
            else
            {
                MATH_CHECK(hierarchy.destroySubtree(node.handle));
                for (int i = 0; i < referenceSlots; ++i)
                {
                    ReferenceNode& entry = reference[static_cast<std::size_t>(i)];
                    if (entry.alive && HasAncestor(reference, i, index))
                    {
                        destroyed.push_back(entry.handle);
                        entry.alive = false;
                    }
                }
            }
        }

        if (operation % 13 == 0)
            hierarchy.updateWorldMatrices();
        std::size_t actualCount = 0;
        for (int i = 0; i < referenceSlots; ++i)
        {
            const ReferenceNode& node = reference[static_cast<std::size_t>(i)];
            if (!node.alive)
                continue;
            ++actualCount;
            Mat4 actual;
            MATH_CHECK(hierarchy.tryGetWorldMatrix(node.handle, actual));
            MATH_CHECK(actual.isEqual(RecomputeWorld(reference, i), 2e-4f));
            TransformHandle parent;
            MATH_CHECK(hierarchy.tryGetParent(node.handle, parent));
            MATH_CHECK(parent == (node.parent == noParent ? TransformHandle{} : reference[static_cast<std::size_t>(node.parent)].handle));
        }
        MATH_CHECK(hierarchy.size() == actualCount);
        if (!destroyed.empty())
            MATH_CHECK(!hierarchy.isValid(destroyed[random() % destroyed.size()]));
    }
    for (const auto handle : destroyed)
        MATH_CHECK(!hierarchy.isValid(handle));
}

MATH_TEST(Hierarchy_RandomizedKeepWorldAcrossUniformParents)
{
    TransformHierarchy hierarchy;
    const auto a = hierarchy.create();
    const auto b = hierarchy.create();
    const auto child = hierarchy.create(Transform(Vec3(1, -0.5f, 0.25f),
        Quat(Rot1::X, 0.75f), Vec3(2, -3, 0.5f)), a);
    const auto leaf = hierarchy.create(Transform(Vec3(-1, 2, 3)), child);
    std::mt19937 random(0x6b776f72u);
    for (int i = 0; i < 10000; ++i)
    {
        const auto source = i % 2 == 0 ? a : b;
        const auto destination = i % 2 == 0 ? b : a;
        Transform sourceLocal = SampleTransform(random), destinationLocal = SampleTransform(random);
        const float sourceScale = 0.8f + 0.1f * Sample(random);
        const float destinationScale = 0.8f + 0.1f * Sample(random);
        sourceLocal.scale.set(sourceScale, sourceScale, sourceScale);
        destinationLocal.scale.set(destinationScale, destinationScale, destinationScale);
        MATH_CHECK(hierarchy.setLocalTransform(source, sourceLocal));
        MATH_CHECK(hierarchy.setLocalTransform(destination, destinationLocal));
        // Reset each sample so the comparison measures one reparent, without accumulated roundoff.
        MATH_CHECK(hierarchy.setLocalTransform(child, Transform(Vec3(1, -0.5f, 0.25f),
            Quat(Rot1::X, 0.75f), Vec3(2, -3, 0.5f))));
        Mat4 before, leafBefore;
        MATH_CHECK(hierarchy.tryGetWorldMatrix(child, before));
        MATH_CHECK(hierarchy.tryGetWorldMatrix(leaf, leafBefore));
        MATH_CHECK(hierarchy.reparent(child, destination, ReparentMode::KeepWorld));
        Mat4 after, leafAfter;
        MATH_CHECK(hierarchy.tryGetWorldMatrix(child, after) && after.isEqual(before, 3e-5f));
        MATH_CHECK(hierarchy.tryGetWorldMatrix(leaf, leafAfter) && leafAfter.isEqual(leafBefore, 3e-5f));
    }
}

MATH_TEST(Hierarchy_KeepWorldExactRepresentableSweep)
{
    int rejected = 0, mismatch = 0;
    for (int scale = 1; scale <= 20; ++scale)
    {
        for (int i = 1; i <= 256; ++i)
        {
            TransformHierarchy hierarchy;
            const float factor = static_cast<float>(scale);
            const Transform parentTransform(Vec3(static_cast<float>(i * scale + 1), 0, 0), Quat(), Vec3(factor, factor, factor));
            const Transform childTransform(Vec3(1, 0, 0), Quat(), Vec3(factor, factor, factor));
            const Transform expected(Vec3(-static_cast<float>(i), 0, 0));
            const Mat4 initial = childTransform.toMatrix();
            MATH_CHECK((expected.toMatrix() * parentTransform.toMatrix()).isEqual(initial, 0.0f));
            const auto parent = hierarchy.create(parentTransform);
            const auto child = hierarchy.create(childTransform);
            if (!hierarchy.reparent(child, parent, ReparentMode::KeepWorld))
            {
                ++rejected;
                continue;
            }
            TransformHandle actualParent;
            Transform local;
            Mat4 world;
            MATH_CHECK(hierarchy.tryGetParent(child, actualParent) && actualParent == parent);
            MATH_CHECK(hierarchy.tryGetLocalTransform(child, local));
            MATH_CHECK(local.position.isEqual(expected.position, 0.0f));
            MATH_CHECK(local.scale.isEqual(expected.scale, 0.0f));
            MATH_CHECK(hierarchy.tryGetWorldMatrix(child, world));
            if (!world.isEqual(initial, 0.0f))
                ++mismatch;
        }
    }
    std::printf("Exact sweep: 5120 cases, %d rejected, %d world mismatches\n", rejected, mismatch);
    MATH_CHECK(rejected == 0);
    MATH_CHECK(mismatch == 0);
}

MATH_TEST(Hierarchy_KeepWorldNegativeScaleAxes)
{
    for (int axis = 0; axis < 3; ++axis)
    {
        for (float sign : {-1.0f, 1.0f})
        {
            TransformHierarchy hierarchy;
            Vec3 position;
            if (axis == 0) position.x(sign * 218.0f);
            if (axis == 1) position.y(sign * 218.0f);
            if (axis == 2) position.z(sign * 218.0f);
            const Vec3 scale(-7, -7, -7);
            const auto parent = hierarchy.create(Transform(position, Quat(), scale));
            Vec3 childPosition;
            if (axis == 0) childPosition.x(sign);
            if (axis == 1) childPosition.y(sign);
            if (axis == 2) childPosition.z(sign);
            const auto child = hierarchy.create(Transform(childPosition, Quat(), scale));
            const Mat4 original = Transform(childPosition, Quat(), scale).toMatrix();
            MATH_CHECK(hierarchy.reparent(child, parent, ReparentMode::KeepWorld));
            Transform local;
            MATH_CHECK(hierarchy.tryGetLocalTransform(child, local));
            Vec3 expected;
            if (axis == 0) expected.x(sign * 31.0f);
            if (axis == 1) expected.y(sign * 31.0f);
            if (axis == 2) expected.z(sign * 31.0f);
            MATH_CHECK(local.position.isEqual(expected, 0.0f));
            Mat4 actual;
            MATH_CHECK(hierarchy.tryGetWorldMatrix(child, actual) && actual.isEqual(original, 0.0f));
        }
    }
}
