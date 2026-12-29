#include "Arcspan/Scene/TransformHierarchy.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Arcspan::Scene
{
    namespace
    {
        using namespace Math;

        std::uint64_t AcquireOwner()
        {
            static std::uint64_t nextOwner = 1;
            if (nextOwner == 0)
                throw std::length_error("TransformHierarchy owner identifiers exhausted");
            return nextOwner++;
        }

        constexpr Row4 rows[] = {Row4::i0, Row4::i1, Row4::i2, Row4::i3};

        bool IsFinite(const Mat4& matrix) noexcept
        {
            for (const Row4 row : rows)
            {
                const Vec4 value = matrix.get(row);
                if (!std::isfinite(value.x()) || !std::isfinite(value.y()) ||
                    !std::isfinite(value.z()) || !std::isfinite(value.w()))
                    return false;
            }
            return true;
        }

        bool TryRelativeAffine(const Mat4& world, const Mat4& parent, const Mat4& inverse, Mat4& out) noexcept
        {
            constexpr double limit = std::numeric_limits<float>::max();
            Vec4 local[4];
            for (int row = 0; row < 4; ++row)
            {
                const Vec4 source = world.get(rows[row]);
                const bool translation = row == 3;
                // With row vectors, local offset = (world offset - parent offset) * inverseLinear.
                const double x = static_cast<double>(source.x()) - (translation ? parent.m12() : 0.0);
                const double y = static_cast<double>(source.y()) - (translation ? parent.m13() : 0.0);
                const double z = static_cast<double>(source.z()) - (translation ? parent.m14() : 0.0);
                double resultX = x * inverse.m0() + y * inverse.m4() + z * inverse.m8();
                double resultY = x * inverse.m1() + y * inverse.m5() + z * inverse.m9();
                double resultZ = x * inverse.m2() + y * inverse.m6() + z * inverse.m10();
                if (translation)
                {
                    // Correct the error from float-rounded inverse coefficients
                    // using the residual against the original parent matrix.
                    const double dx = x - (resultX * parent.m0() + resultY * parent.m4() + resultZ * parent.m8());
                    const double dy = y - (resultX * parent.m1() + resultY * parent.m5() + resultZ * parent.m9());
                    const double dz = z - (resultX * parent.m2() + resultY * parent.m6() + resultZ * parent.m10());
                    resultX += dx * inverse.m0() + dy * inverse.m4() + dz * inverse.m8();
                    resultY += dx * inverse.m1() + dy * inverse.m5() + dz * inverse.m9();
                    resultZ += dx * inverse.m2() + dy * inverse.m6() + dz * inverse.m10();
                }
                if (!(std::abs(resultX) <= limit && std::abs(resultY) <= limit && std::abs(resultZ) <= limit))
                    return false;
                local[row].set(static_cast<float>(resultX), static_cast<float>(resultY),
                    static_cast<float>(resultZ), translation ? 1.0f : 0.0f);
            }
            out = Mat4(local[0], local[1], local[2], local[3]);
            return true;
        }

        bool PreservesWorld(const Mat4& expected, const Mat4& candidate) noexcept
        {
            constexpr double relativeTolerance = 1e-5;
            for (const Row4 row : rows)
            {
                const Vec4 a = expected.get(row), b = candidate.get(row);
                const double original[] = {a.x(), a.y(), a.z()};
                const double result[] = {b.x(), b.y(), b.z()};
                const double rowScale = std::max({std::abs(original[0]), std::abs(original[1]), std::abs(original[2])});
                for (int i = 0; i < 3; ++i)
                {
                    const double tolerance = row == Row4::i3
                        ? 5e-6 + relativeTolerance * std::abs(original[i])
                        : 2.0 * std::numeric_limits<float>::denorm_min() + relativeTolerance * rowScale;
                    if (!(std::abs(result[i] - original[i]) <= tolerance))
                        return false;
                }
                if (a.w() != b.w())
                    return false;
            }
            return true;
        }
    }

    TransformHierarchy::TransformHierarchy() : _owner(AcquireOwner()) {}

    TransformHandle TransformHierarchy::create(const Math::Transform& local, TransformHandle parent)
    {
        if (!local.isFinite() || (parent && !isValid(parent)))
            return {};

        Index index = _freeHead;
        if (index == none)
        {
            if (_nodes.size() >= none)
                return {};
            index = static_cast<Index>(_nodes.size());
            _nodes.emplace_back();
        }
        else
        {
            const std::uint32_t generation = _nodes[index].generation;
            _freeHead = _nodes[index].previousSibling;
            _nodes[index] = Node{};
            _nodes[index].generation = generation;
        }

        Node& node = _nodes[index];
        node.local = local;
        node.occupied = true;
        attach(index, parent ? parent._index : none);
        enqueueDirty(index);
        ++_activeCount;
        return handleFor(index);
    }

    bool TransformHierarchy::isValid(TransformHandle handle) const noexcept
    {
        return handle._owner == _owner && handle._index < _nodes.size() &&
            _nodes[handle._index].occupied && _nodes[handle._index].generation == handle._generation;
    }

    void TransformHierarchy::reserve(std::size_t count)
    {
        if (count > none)
            throw std::length_error("TransformHierarchy capacity exceeds index range");
        _nodes.reserve(count);
    }

    void TransformHierarchy::clear() noexcept
    {
        _dirtyHead = none;
        _freeHead = none;
        for (std::size_t i = _nodes.size(); i > 0; --i)
        {
            const auto index = static_cast<Index>(i - 1);
            Node& node = _nodes[index];
            if (node.occupied)
                recycle(index);
            else if (node.generation != 0)
            {
                node.previousSibling = _freeHead;
                _freeHead = index;
            }
        }
        _activeCount = 0;
    }

    bool TransformHierarchy::tryGetLocalTransform(TransformHandle handle, Math::Transform& out) const noexcept
    {
        if (!isValid(handle))
            return false;
        out = _nodes[handle._index].local;
        return true;
    }

    bool TransformHierarchy::tryGetParent(TransformHandle handle, TransformHandle& out) const noexcept
    {
        if (!isValid(handle))
            return false;
        out = handleFor(_nodes[handle._index].parent);
        return true;
    }

    bool TransformHierarchy::tryGetFirstChild(TransformHandle handle, TransformHandle& out) const noexcept
    {
        if (!isValid(handle))
            return false;
        out = handleFor(_nodes[handle._index].firstChild);
        return true;
    }

    bool TransformHierarchy::tryGetNextSibling(TransformHandle handle, TransformHandle& out) const noexcept
    {
        if (!isValid(handle))
            return false;
        out = handleFor(_nodes[handle._index].nextSibling);
        return true;
    }

    bool TransformHierarchy::tryGetWorldMatrix(TransformHandle handle, Math::Mat4& out) noexcept
    {
        if (!isValid(handle))
            return false;
        resolveWorld(handle._index);
        const Node& node = _nodes[handle._index];
        if (!node.worldValid)
            return false;
        out = node.world;
        return true;
    }

    void TransformHierarchy::updateWorldMatrices() noexcept
    {
        while (_dirtyHead != none)
            resolveWorld(_dirtyHead);
    }

    bool TransformHierarchy::setLocalTransform(TransformHandle handle, const Math::Transform& local) noexcept
    {
        if (!isValid(handle) || !local.isFinite())
            return false;
        Math::Transform& current = _nodes[handle._index].local;
        const bool changed = !current.position.isEqual(local.position, 0.0f) ||
            !current.rotation.isEqual(local.rotation, 0.0f) || !current.scale.isEqual(local.scale, 0.0f);
        current = local;
        if (changed)
            markDirty(handle._index);
        return true;
    }

    bool TransformHierarchy::setLocalPosition(TransformHandle handle, const Math::Vec3& position) noexcept
    {
        Math::Transform local;
        if (!tryGetLocalTransform(handle, local))
            return false;
        local.position = position;
        return setLocalTransform(handle, local);
    }

    bool TransformHierarchy::setLocalRotation(TransformHandle handle, const Math::Quat& rotation) noexcept
    {
        Math::Transform local;
        if (!tryGetLocalTransform(handle, local))
            return false;
        local.rotation = rotation;
        return setLocalTransform(handle, local);
    }

    bool TransformHierarchy::setLocalScale(TransformHandle handle, const Math::Vec3& scale) noexcept
    {
        Math::Transform local;
        if (!tryGetLocalTransform(handle, local))
            return false;
        local.scale = scale;
        return setLocalTransform(handle, local);
    }

    bool TransformHierarchy::reparent(TransformHandle child, TransformHandle parent, ReparentMode mode) noexcept
    {
        if (!isValid(child) || (parent && !isValid(parent)) ||
            (mode != ReparentMode::KeepLocal && mode != ReparentMode::KeepWorld))
            return false;
        const Index index = child._index;
        const Index newParent = parent ? parent._index : none;
        if (_nodes[index].parent == newParent)
            return true;
        for (Index ancestor = newParent; ancestor != none; ancestor = _nodes[ancestor].parent)
        {
            if (ancestor == index)
                return false;
        }

        if (mode == ReparentMode::KeepWorld)
        {
            Math::Mat4 oldWorld;
            if (!tryGetWorldMatrix(child, oldWorld))
                return false;

            Math::Mat4 newLocal = oldWorld;
            Math::Mat4 parentWorld(Math::Identity);
            if (parent)
            {
                Math::Mat4 inverse;
                if (!tryGetWorldMatrix(parent, parentWorld) || !parentWorld.tryInverse(inverse) ||
                    !TryRelativeAffine(oldWorld, parentWorld, inverse, newLocal))
                    return false;
            }

            Math::Transform local;
            if (!Math::Transform::tryFromMatrix(newLocal, local))
                return false;
            const Math::Mat4 reconstructed = parent ? local.toMatrix() * parentWorld : local.toMatrix();
            if (!PreservesWorld(oldWorld, reconstructed))
                return false;
            _nodes[index].local = local;
        }

        unlink(index);
        attach(index, newParent);
        markDirty(index);
        return true;
    }

    bool TransformHierarchy::detach(TransformHandle child, ReparentMode mode) noexcept
    {
        return reparent(child, {}, mode);
    }

    bool TransformHierarchy::destroySubtree(TransformHandle root) noexcept
    {
        if (!isValid(root))
            return false;
        unlink(root._index);
        for (Index index = root._index; index != none;)
        {
            const Index next = nextInSubtree(index, root._index, true);
            if (_nodes[index].dirty)
                dequeueDirty(index);
            recycle(index);
            --_activeCount;
            index = next;
        }
        return true;
    }

    TransformHandle TransformHierarchy::handleFor(Index index) const noexcept
    {
        return index == none ? TransformHandle{} : TransformHandle(_owner, index, _nodes[index].generation);
    }

    TransformHierarchy::Index TransformHierarchy::nextInSubtree(Index index, Index root, bool descend) const noexcept
    {
        if (descend && _nodes[index].firstChild != none)
            return _nodes[index].firstChild;
        while (index != root)
        {
            if (_nodes[index].nextSibling != none)
                return _nodes[index].nextSibling;
            index = _nodes[index].parent;
        }
        return none;
    }

    void TransformHierarchy::attach(Index index, Index parent) noexcept
    {
        Node& node = _nodes[index];
        node.parent = parent;
        if (parent == none)
            return;
        Index& firstChild = _nodes[parent].firstChild;
        node.nextSibling = firstChild;
        if (firstChild != none)
            _nodes[firstChild].previousSibling = index;
        firstChild = index;
    }

    void TransformHierarchy::unlink(Index index) noexcept
    {
        Node& node = _nodes[index];
        if (node.previousSibling != none)
            _nodes[node.previousSibling].nextSibling = node.nextSibling;
        else if (node.parent != none)
            _nodes[node.parent].firstChild = node.nextSibling;
        if (node.nextSibling != none)
            _nodes[node.nextSibling].previousSibling = node.previousSibling;
        node.parent = node.previousSibling = node.nextSibling = none;
    }

    void TransformHierarchy::markDirty(Index root) noexcept
    {
        for (Index index = root; index != none;)
        {
            // A dirty node already has a dirty subtree.
            const bool visitChildren = !_nodes[index].dirty;
            if (visitChildren)
                enqueueDirty(index);
            index = nextInSubtree(index, root, visitChildren);
        }
    }

    void TransformHierarchy::enqueueDirty(Index index) noexcept
    {
        Node& node = _nodes[index];
        node.dirty = true;
        node.nextDirty = _dirtyHead;
        if (_dirtyHead != none)
            _nodes[_dirtyHead].previousDirty = index;
        _dirtyHead = index;
    }

    void TransformHierarchy::dequeueDirty(Index index) noexcept
    {
        Node& node = _nodes[index];
        if (node.previousDirty != none)
            _nodes[node.previousDirty].nextDirty = node.nextDirty;
        else
            _dirtyHead = node.nextDirty;
        if (node.nextDirty != none)
            _nodes[node.nextDirty].previousDirty = node.previousDirty;
        node.previousDirty = node.nextDirty = none;
        node.dirty = false;
    }

    void TransformHierarchy::resolveWorld(Index index) noexcept
    {
        if (!_nodes[index].dirty)
            return;
        Index root = index;
        while (_nodes[root].parent != none && _nodes[_nodes[root].parent].dirty)
            root = _nodes[root].parent;
        for (Index current = root; current != none; current = nextInSubtree(current, root, true))
        {
            Node& node = _nodes[current];
            node.world = node.local.toMatrix();
            if (node.parent != none)
                node.world *= _nodes[node.parent].world;
            node.worldValid = IsFinite(node.world);
            dequeueDirty(current);
        }
    }

    void TransformHierarchy::recycle(Index index) noexcept
    {
        Node& node = _nodes[index];
        node.occupied = false;
        // Keep the DFS links intact until the destruction walk is complete.
        if (node.generation == std::numeric_limits<std::uint32_t>::max())
            node.generation = 0;
        else
        {
            ++node.generation;
            node.previousSibling = _freeHead;
            _freeHead = index;
        }
    }
}
