#include "Arcspan/Scene/TransformHierarchy.h"
#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <cstdio>
#include <limits>
#include <type_traits>

using namespace Arcspan::Math;
using namespace Arcspan::Scene;

static_assert(sizeof(TransformHandle) == 16 && std::is_trivially_copyable_v<TransformHandle>);
static_assert(!std::is_copy_constructible_v<TransformHierarchy> && !std::is_move_constructible_v<TransformHierarchy>);

namespace Arcspan::Scene::Testing
{
    struct TransformHierarchyAccess
    {
        static_assert(sizeof(TransformHierarchy::Node) == 144 && alignof(TransformHierarchy::Node) == 16);

        static std::size_t IndexOf(const TransformHierarchy& hierarchy, TransformHandle handle)
        {
            for (std::uint32_t index = 0; index < hierarchy._nodes.size(); ++index)
            {
                if (hierarchy.handleFor(index) == handle)
                    return index;
            }
            return hierarchy._nodes.size();
        }

        static bool IsDirty(const TransformHierarchy& hierarchy, TransformHandle handle)
        {
            return hierarchy._nodes.at(IndexOf(hierarchy, handle)).dirty;
        }

        static bool HasDirtyNodes(const TransformHierarchy& hierarchy)
        {
            return hierarchy._dirtyHead != TransformHierarchy::none;
        }

        static TransformHandle SetLastGeneration(TransformHierarchy& hierarchy, TransformHandle handle)
        {
            const auto index = static_cast<std::uint32_t>(IndexOf(hierarchy, handle));
            hierarchy._nodes.at(index).generation = std::numeric_limits<std::uint32_t>::max();
            return hierarchy.handleFor(index);
        }
    };
}

namespace
{
    using Access = Arcspan::Scene::Testing::TransformHierarchyAccess;
    constexpr float tolerance = 3e-5f;
    constexpr float inf = std::numeric_limits<float>::infinity();

    Mat4 World(TransformHierarchy& hierarchy, TransformHandle handle)
    {
        Mat4 world;
        MATH_CHECK(hierarchy.tryGetWorldMatrix(handle, world));
        return world;
    }

    Transform Local(const TransformHierarchy& hierarchy, TransformHandle handle)
    {
        Transform local;
        MATH_CHECK(hierarchy.tryGetLocalTransform(handle, local));
        return local;
    }

    TransformHandle Parent(const TransformHierarchy& hierarchy, TransformHandle handle)
    {
        TransformHandle parent;
        MATH_CHECK(hierarchy.tryGetParent(handle, parent));
        return parent;
    }
}

MATH_TEST(Hierarchy_EmptyAndHandleOwnership)
{
    std::printf("Scene storage: %zu-byte handle, %zu-byte hierarchy object\n",
        sizeof(TransformHandle), sizeof(TransformHierarchy));
    TransformHierarchy hierarchy, other;
    Transform sentinel(Vec3(1, 2, 3));
    Mat4 world(Identity);
    MATH_CHECK(hierarchy.size() == 0);
    MATH_CHECK(!hierarchy.isValid({}));
    MATH_CHECK(!hierarchy.tryGetWorldMatrix({}, world) && world.isIdentity(0.0f));
    MATH_CHECK(!hierarchy.tryGetLocalTransform({}, sentinel) && sentinel.position.isEqual(Vec3(1, 2, 3), 0.0f));
    MATH_CHECK(!hierarchy.destroySubtree({}));
    hierarchy.updateWorldMatrices();
    hierarchy.clear();

    const auto handle = hierarchy.create();
    const auto foreign = other.create();
    MATH_CHECK(handle != foreign);
    MATH_CHECK(!hierarchy.isValid(foreign) && !other.isValid(handle));
    MATH_CHECK(!hierarchy.create(Transform(), foreign));
    MATH_CHECK(!hierarchy.reparent(handle, foreign, ReparentMode::KeepLocal));
    MATH_CHECK(!hierarchy.setLocalPosition(foreign, Vec3(1, 2, 3)));
    TransformHandle parent = handle;
    MATH_CHECK(!hierarchy.tryGetParent(foreign, parent) && parent == handle);
    MATH_CHECK(!hierarchy.tryGetFirstChild(foreign, parent) && parent == handle);
    MATH_CHECK(!hierarchy.tryGetNextSibling(foreign, parent) && parent == handle);
}

MATH_TEST(Hierarchy_CharacterAndChildren)
{
    TransformHierarchy hierarchy;
    const auto character = hierarchy.create(Transform(Vec3(10, 0, 0)));
    const auto arm = hierarchy.create({}, character);
    const auto hand = hierarchy.create(Transform(Vec3(2, 0, 0)), arm);
    const auto weapon = hierarchy.create(Transform(Vec3(1, 0, 0)), hand);
    const auto muzzle = hierarchy.create(Transform(Vec3(0.5f, 0, 0)), weapon);
    const auto otherRoot = hierarchy.create(Transform(Vec3(0, 3, 0)));
    const auto otherHand = hierarchy.create({}, arm);
    hierarchy.updateWorldMatrices();

    MATH_CHECK(hierarchy.size() == 7);
    MATH_CHECK(World(hierarchy, muzzle).isEqual(Trans(13.5f, 0, 0), 0.0f));
    MATH_CHECK(World(hierarchy, otherRoot).isEqual(Trans(0, 3, 0), 0.0f));
    MATH_CHECK(!Parent(hierarchy, character));
    MATH_CHECK(Parent(hierarchy, muzzle) == weapon);
    TransformHandle child;
    MATH_CHECK(hierarchy.tryGetFirstChild(arm, child) && child == otherHand);
    MATH_CHECK(hierarchy.tryGetNextSibling(child, child) && child == hand);
    MATH_CHECK(hierarchy.tryGetNextSibling(child, child) && !child);
    MATH_CHECK(hierarchy.tryGetFirstChild(muzzle, child) && !child);
}

MATH_TEST(Hierarchy_DirtyCacheAndAffineWorld)
{
    TransformHierarchy hierarchy;
    const auto root = hierarchy.create();
    const auto child = hierarchy.create({}, root);
    const auto leaf = hierarchy.create(Transform(Vec3(1, 2, 3)), child);
    const auto sibling = hierarchy.create({}, root);
    const auto unrelated = hierarchy.create(Transform(Vec3(-3, 0, 1)));
    hierarchy.updateWorldMatrices();
    MATH_CHECK(!Access::HasDirtyNodes(hierarchy));
    MATH_CHECK(hierarchy.setLocalPosition(root, Vec3()) && !Access::HasDirtyNodes(hierarchy));

    MATH_CHECK(hierarchy.setLocalRotation(child, Quat(Rot1::Z, MATH_PI4)));
    MATH_CHECK(Access::IsDirty(hierarchy, child) && Access::IsDirty(hierarchy, leaf));
    MATH_CHECK(!Access::IsDirty(hierarchy, root) && !Access::IsDirty(hierarchy, sibling));
    MATH_CHECK(hierarchy.setLocalScale(root, Vec3(-2, 1, 1)));
    MATH_CHECK(hierarchy.setLocalPosition(root, Vec3(4, 5, 6)));
    MATH_CHECK(!Access::IsDirty(hierarchy, unrelated));
    MATH_CHECK(Access::IsDirty(hierarchy, sibling));

    const Mat4 expected = Rot(Rot1::Z, MATH_PI4) * Scale(-2, 1, 1) * Trans(4, 5, 6);
    const Mat4 childWorld = World(hierarchy, child);
    MATH_CHECK(childWorld.isEqual(expected, tolerance));
    MATH_CHECK(World(hierarchy, leaf).isEqual(Trans(1, 2, 3) * expected, tolerance));
    MATH_CHECK(!Access::HasDirtyNodes(hierarchy));
    Transform rejected;
    MATH_CHECK(!Transform::tryFromMatrix(childWorld, rejected));
    MATH_CHECK(World(hierarchy, unrelated).isEqual(Trans(-3, 0, 1), 0.0f));
    hierarchy.updateWorldMatrices();
    MATH_CHECK(!Access::HasDirtyNodes(hierarchy));
}

MATH_TEST(Hierarchy_ReparentKeepLocalAndCycles)
{
    TransformHierarchy hierarchy;
    const auto a = hierarchy.create(Transform(Vec3(2, 0, 0)));
    const auto b = hierarchy.create(Transform(Vec3(0, 3, 0)));
    const auto child = hierarchy.create(Transform(Vec3(0, 0, 4)), a);
    const auto leaf = hierarchy.create({}, child);
    hierarchy.updateWorldMatrices();
    MATH_CHECK(!hierarchy.reparent(child, child, ReparentMode::KeepLocal));
    MATH_CHECK(!hierarchy.reparent(a, leaf, ReparentMode::KeepWorld));
    MATH_CHECK(!hierarchy.reparent({}, a, ReparentMode::KeepLocal));
    MATH_CHECK(hierarchy.reparent(child, a, ReparentMode::KeepWorld) && !Access::HasDirtyNodes(hierarchy));
    MATH_CHECK(hierarchy.reparent(child, b, ReparentMode::KeepLocal));
    MATH_CHECK(Parent(hierarchy, child) == b && Parent(hierarchy, leaf) == child);
    MATH_CHECK(Local(hierarchy, child).position.isEqual(Vec3(0, 0, 4), 0.0f));
    MATH_CHECK(World(hierarchy, leaf).isEqual(Trans(0, 3, 4), 0.0f));

    MATH_CHECK(hierarchy.detach(child, ReparentMode::KeepLocal));
    MATH_CHECK(!Parent(hierarchy, child));
    MATH_CHECK(World(hierarchy, leaf).isEqual(Trans(0, 0, 4), 0.0f));
    MATH_CHECK(hierarchy.destroySubtree(b));
    MATH_CHECK(!hierarchy.reparent(child, b, ReparentMode::KeepLocal));
}

MATH_TEST(Hierarchy_ReparentKeepWorldAndDetach)
{
    TransformHierarchy hierarchy;
    const auto source = hierarchy.create(Transform(Vec3(1, 2, 3),
        Quat(Rot1::Y, 0.3f), Vec3(2, 2, 2)));
    const auto destination = hierarchy.create(Transform(Vec3(-2, 1, -1),
        Quat(Rot1::X, 0.4f), Vec3(-2, 2, 2)));
    const auto child = hierarchy.create(Transform(Vec3(3, 1, 2), Quat(Rot1::Z, 0.7f), Vec3(1, 2, 3)), source);
    const auto leaf = hierarchy.create(Transform(Vec3(1, -2, 0.5f)), child);
    const Mat4 world = World(hierarchy, child), leafWorld = World(hierarchy, leaf);
    const Transform formerLocal = Local(hierarchy, child);
    MATH_CHECK(hierarchy.reparent(child, destination, ReparentMode::KeepWorld));
    MATH_CHECK(Parent(hierarchy, child) == destination);
    MATH_CHECK(!Local(hierarchy, child).isEqual(formerLocal));
    MATH_CHECK(World(hierarchy, child).isEqual(world, tolerance));
    MATH_CHECK(World(hierarchy, leaf).isEqual(leafWorld, tolerance));

    MATH_CHECK(hierarchy.detach(child, ReparentMode::KeepWorld));
    MATH_CHECK(!Parent(hierarchy, child));
    MATH_CHECK(Local(hierarchy, child).toMatrix().isEqual(world, tolerance));
    MATH_CHECK(World(hierarchy, leaf).isEqual(leafWorld, tolerance));
}

MATH_TEST(Hierarchy_ReparentFailurePreservesState)
{
    TransformHierarchy hierarchy;
    const auto source = hierarchy.create();
    const auto singular = hierarchy.create(Transform(Vec3(), Quat(), Vec3(0, 1, 1)));
    const auto scaled = hierarchy.create(Transform(Vec3(), Quat(), Vec3(2, 1, 1)));
    const auto distant = hierarchy.create(Transform(Vec3(std::numeric_limits<float>::max(), 0, 0)));
    const auto rotated = hierarchy.create(Transform(Vec3(1, 0, 0), Quat(Rot1::Z, MATH_PI4), Vec3(1, 1, 1)), source);
    const auto leaf = hierarchy.create({}, rotated);
    const Mat4 initialWorld = World(hierarchy, rotated);
    const Transform initialLocal = Local(hierarchy, rotated);
    for (const auto target : {singular, scaled, distant})
    {
        MATH_CHECK(!hierarchy.reparent(rotated, target, ReparentMode::KeepWorld));
        MATH_CHECK(Parent(hierarchy, rotated) == source && Parent(hierarchy, leaf) == rotated);
        MATH_CHECK(Local(hierarchy, rotated).isEqual(initialLocal, 0.0f));
        MATH_CHECK(World(hierarchy, rotated).isEqual(initialWorld, 0.0f));
    }
    MATH_CHECK(hierarchy.reparent(rotated, scaled, ReparentMode::KeepLocal));
    const Mat4 sheared = World(hierarchy, rotated);
    MATH_CHECK(!hierarchy.detach(rotated, ReparentMode::KeepWorld));
    MATH_CHECK(Parent(hierarchy, rotated) == scaled && Parent(hierarchy, leaf) == rotated);
    MATH_CHECK(World(hierarchy, rotated).isEqual(sheared, 0.0f));
}

MATH_TEST(Hierarchy_DestroyReuseAndClear)
{
    TransformHierarchy hierarchy;
    const auto root = hierarchy.create();
    const auto previous = hierarchy.create({}, root);
    const auto doomed = hierarchy.create({}, root);
    const auto next = hierarchy.create({}, root);
    const auto grandchild = hierarchy.create({}, doomed);
    const auto independent = hierarchy.create();
    const std::size_t destroyedIndex = Access::IndexOf(hierarchy, doomed);
    // Destroy with a pending dirty subtree, before any world update.
    MATH_CHECK(hierarchy.destroySubtree(doomed));
    MATH_CHECK(!hierarchy.isValid(doomed) && !hierarchy.isValid(grandchild));
    MATH_CHECK(!hierarchy.destroySubtree(doomed));
    MATH_CHECK(!hierarchy.create({}, doomed));
    MATH_CHECK(Parent(hierarchy, previous) == root && Parent(hierarchy, next) == root);
    TransformHandle sibling;
    MATH_CHECK(hierarchy.tryGetNextSibling(next, sibling) && sibling == previous);
    const auto reusedOne = hierarchy.create();
    const auto reusedTwo = hierarchy.create();
    MATH_CHECK(Access::IndexOf(hierarchy, reusedTwo) == destroyedIndex);
    MATH_CHECK(reusedTwo != doomed && !hierarchy.isValid(doomed) && hierarchy.isValid(reusedOne));
    hierarchy.updateWorldMatrices();
    MATH_CHECK(hierarchy.destroySubtree(root));
    MATH_CHECK(!hierarchy.isValid(root) && !hierarchy.isValid(previous) && !hierarchy.isValid(next));
    MATH_CHECK(hierarchy.isValid(independent) && hierarchy.size() == 3);
    hierarchy.clear();
    MATH_CHECK(hierarchy.size() == 0 && !Access::HasDirtyNodes(hierarchy));
    MATH_CHECK(!hierarchy.isValid(independent) && !hierarchy.isValid(reusedOne));
    for (int i = 0; i < 7; ++i)
        MATH_CHECK(hierarchy.isValid(hierarchy.create()));
    MATH_CHECK(!hierarchy.isValid(reusedTwo) && !hierarchy.isValid(root));
}

MATH_TEST(Hierarchy_GenerationExhaustionRetiresSlot)
{
    TransformHierarchy hierarchy;
    const auto handle = hierarchy.create();
    const auto index = Access::IndexOf(hierarchy, handle);
    const auto lastGeneration = Access::SetLastGeneration(hierarchy, handle);
    MATH_CHECK(!hierarchy.isValid(handle) && hierarchy.isValid(lastGeneration));
    MATH_CHECK(hierarchy.destroySubtree(lastGeneration));
    const auto replacement = hierarchy.create();
    MATH_CHECK(Access::IndexOf(hierarchy, replacement) != index);
    MATH_CHECK(!hierarchy.isValid(lastGeneration) && !hierarchy.isValid(handle));
    const auto replacementIndex = Access::IndexOf(hierarchy, replacement);
    const auto lastBeforeClear = Access::SetLastGeneration(hierarchy, replacement);
    hierarchy.clear();
    const auto nextIndex = Access::IndexOf(hierarchy, hierarchy.create());
    MATH_CHECK(nextIndex != index && nextIndex != replacementIndex);
    MATH_CHECK(!hierarchy.isValid(lastGeneration) && !hierarchy.isValid(lastBeforeClear));
}

MATH_TEST(Hierarchy_NonFiniteLocalAndWorld)
{
    TransformHierarchy hierarchy;
    const auto root = hierarchy.create(Transform(Vec3(), Quat(), Vec3(2, 2, 2)));
    const auto child = hierarchy.create(Transform(Vec3(std::numeric_limits<float>::max(), 0, 0)), root);
    MATH_CHECK(!hierarchy.create(Transform(Vec3(inf, 0, 0)), root));
    MATH_CHECK(!hierarchy.setLocalPosition(root, Vec3(0, inf, 0)));
    MATH_CHECK(!hierarchy.setLocalRotation(root, Quat(0, 0, 0, inf)));
    MATH_CHECK(!hierarchy.setLocalScale(root, Vec3(1, inf, 1)));
    MATH_CHECK(Local(hierarchy, root).scale.isEqual(Vec3(2, 2, 2), 0.0f));
    Mat4 unchanged(Identity);
    MATH_CHECK(!hierarchy.tryGetWorldMatrix(child, unchanged) && unchanged.isIdentity(0.0f));
    MATH_CHECK(!hierarchy.detach(child, ReparentMode::KeepWorld));
    MATH_CHECK(hierarchy.setLocalPosition(child, Vec3(1, 0, 0)));
    MATH_CHECK(hierarchy.tryGetWorldMatrix(child, unchanged));
    MATH_CHECK(unchanged.m12() == 2.0f && Parent(hierarchy, child) == root);
}

MATH_TEST(Hierarchy_KeepWorldExactRelativeTranslation)
{
    for (const float sign : {1.0f, -1.0f})
    {
        TransformHierarchy hierarchy;
        const Vec3 scale(3, 3, 3);
        const auto parent = hierarchy.create(Transform(Vec3(sign * 385, 0, 0), Quat(), scale));
        const auto child = hierarchy.create(Transform(Vec3(sign, 0, 0), Quat(), scale));
        const auto leaf = hierarchy.create(Transform(Vec3(0, 2, 0)), child);
        const Mat4 oldWorld = World(hierarchy, child), leafWorld = World(hierarchy, leaf);
        MATH_CHECK(hierarchy.reparent(child, parent, ReparentMode::KeepWorld));
        const Transform local = Local(hierarchy, child);
        MATH_CHECK(local.position.isEqual(Vec3(-128 * sign, 0, 0), 0.0f));
        MATH_CHECK(local.scale.isEqual(Vec3(1, 1, 1), 0.0f));
        MATH_CHECK(World(hierarchy, child).isEqual(oldWorld, 0.0f));
        MATH_CHECK(World(hierarchy, leaf).isEqual(leafWorld, 0.0f));
        MATH_CHECK(!Access::HasDirtyNodes(hierarchy));
    }
}

MATH_TEST(Hierarchy_KeepWorldAffineParentAndOverflow)
{
    TransformHierarchy hierarchy;
    const auto root = hierarchy.create(Transform(Vec3(1000, -500, 250), Quat(), Vec3(2, 3, 1)));
    const Transform rotated(Vec3(), Quat(Rot1::Z, 0.4f), Vec3(1, 1, 1));
    const auto first = hierarchy.create(rotated, root), second = hierarchy.create(rotated, root);
    const auto child = hierarchy.create({}, first), leaf = hierarchy.create(Transform(Vec3(0, 0, 1)), child);
    const Mat4 world = World(hierarchy, child), leafWorld = World(hierarchy, leaf);
    Transform invalidTrs;
    MATH_CHECK(!Transform::tryFromMatrix(World(hierarchy, second), invalidTrs));
    MATH_CHECK(hierarchy.reparent(child, second, ReparentMode::KeepWorld));
    MATH_CHECK(Local(hierarchy, child).position.isZero(0.0f));
    MATH_CHECK(World(hierarchy, child).isEqual(world, tolerance));
    MATH_CHECK(World(hierarchy, leaf).isEqual(leafWorld, tolerance));
    const float max = std::numeric_limits<float>::max();
    const auto distant = hierarchy.create(Transform(Vec3(max, 0, 0)));
    const auto opposite = hierarchy.create(Transform(Vec3(-max, 0, 0)));
    MATH_CHECK(!hierarchy.reparent(opposite, distant, ReparentMode::KeepWorld));
    MATH_CHECK(!Parent(hierarchy, opposite));
    MATH_CHECK(World(hierarchy, opposite).m12() == -max);
}

MATH_TEST(Hierarchy_KeepWorldScaleSevenPrecision)
{
    TransformHierarchy hierarchy;
    const auto parent = hierarchy.create(Transform(Vec3(218, 0, 0), Quat(), Vec3(7, 7, 7)));
    const auto child = hierarchy.create(Transform(Vec3(1, 0, 0), Quat(), Vec3(7, 7, 7)));
    const auto leaf = hierarchy.create(Transform(Vec3(1, 2, 3)), child);
    const Mat4 initial = World(hierarchy, child), leafInitial = World(hierarchy, leaf);
    MATH_CHECK(hierarchy.reparent(child, parent, ReparentMode::KeepWorld));
    const Transform local = Local(hierarchy, child);
    MATH_CHECK(local.position.isEqual(Vec3(-31, 0, 0), 0.0f));
    MATH_CHECK(local.scale.isEqual(Vec3(1, 1, 1), 0.0f));
    MATH_CHECK(Parent(hierarchy, child) == parent);
    MATH_CHECK(World(hierarchy, child).isEqual(initial, 0.0f));
    MATH_CHECK(World(hierarchy, leaf).isEqual(leafInitial, 0.0f));
    MATH_CHECK(!Access::HasDirtyNodes(hierarchy));
}
