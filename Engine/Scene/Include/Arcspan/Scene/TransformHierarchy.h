#pragma once

#include "TransformHandle.h"
#include "Arcspan/Math/Transform.h"

#include <cstddef>
#include <vector>

namespace Arcspan::Scene
{
    namespace Testing { struct TransformHierarchyAccess; }

    enum class ReparentMode { KeepLocal, KeepWorld };

    // Create, access and destroy hierarchies on the scene thread.
    class TransformHierarchy final
    {
    public:
        TransformHierarchy();
        TransformHierarchy(const TransformHierarchy&) = delete;
        TransformHierarchy& operator=(const TransformHierarchy&) = delete;
        TransformHierarchy(TransformHierarchy&&) = delete;
        TransformHierarchy& operator=(TransformHierarchy&&) = delete;

        // An empty parent creates a root. Invalid arguments return an empty handle.
        [[nodiscard]] TransformHandle create(const Math::Transform& local = {}, TransformHandle parent = {});
        [[nodiscard]] bool isValid(TransformHandle handle) const noexcept;
        [[nodiscard]] std::size_t size() const noexcept { return _activeCount; }
        void reserve(std::size_t count);
        void clear() noexcept;

        // Failed queries preserve out. Successful relationship queries produce an
        // empty handle when a parent, first child or next sibling is absent.
        [[nodiscard]] bool tryGetLocalTransform(TransformHandle handle, Math::Transform& out) const noexcept;
        [[nodiscard]] bool tryGetParent(TransformHandle handle, TransformHandle& out) const noexcept;
        [[nodiscard]] bool tryGetFirstChild(TransformHandle handle, TransformHandle& out) const noexcept;
        [[nodiscard]] bool tryGetNextSibling(TransformHandle handle, TransformHandle& out) const noexcept;
        [[nodiscard]] bool tryGetWorldMatrix(TransformHandle handle, Math::Mat4& out) noexcept;
        void updateWorldMatrices() noexcept;

        [[nodiscard]] bool setLocalTransform(TransformHandle handle, const Math::Transform& local) noexcept;
        [[nodiscard]] bool setLocalPosition(TransformHandle handle, const Math::Vec3& position) noexcept;
        [[nodiscard]] bool setLocalRotation(TransformHandle handle, const Math::Quat& rotation) noexcept;
        [[nodiscard]] bool setLocalScale(TransformHandle handle, const Math::Vec3& scale) noexcept;

        [[nodiscard]] bool reparent(TransformHandle child, TransformHandle parent, ReparentMode mode) noexcept;
        [[nodiscard]] bool detach(TransformHandle child, ReparentMode mode) noexcept;
        [[nodiscard]] bool destroySubtree(TransformHandle root) noexcept;

    private:
        friend struct Testing::TransformHierarchyAccess;

        using Index = std::uint32_t;
        static constexpr Index none = TransformHandle::invalidIndex;

        struct Node
        {
            Math::Transform local;
            Math::Mat4 world;
            Index parent = none;
            Index firstChild = none;
            Index nextSibling = none;
            Index previousSibling = none; // Free slots use this field as the free-list link.
            Index previousDirty = none;
            Index nextDirty = none;
            std::uint32_t generation = 1; // Zero marks a retired slot.
            bool occupied = false;
            bool dirty = false;
            bool worldValid = false;
        };

        [[nodiscard]] TransformHandle handleFor(Index index) const noexcept;
        [[nodiscard]] Index nextInSubtree(Index index, Index root, bool descend) const noexcept;
        void attach(Index index, Index parent) noexcept;
        void unlink(Index index) noexcept;
        void markDirty(Index root) noexcept;
        void enqueueDirty(Index index) noexcept;
        void dequeueDirty(Index index) noexcept;
        void resolveWorld(Index index) noexcept;
        void recycle(Index index) noexcept;

        const std::uint64_t _owner;
        std::vector<Node> _nodes;
        std::size_t _activeCount = 0;
        Index _freeHead = none;
        Index _dirtyHead = none;
    };
}
