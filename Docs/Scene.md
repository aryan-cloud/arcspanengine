# Scene transform hierarchy

[Transform mathematics](Transform.md) | [Scalar math guide](Math.md)

The Scene module also provides a [camera](Camera.md). Its hierarchy synchronization copies a checked rigid world pose; it does not retain the hierarchy.

## Responsibilities and ownership

<code>Arcspan::Scene::TransformHierarchy</code> owns a forest of local TRS values and cached world matrices. It uses a contiguous vector of slots with index-based links. There is no allocation per node and no dependency on the engine allocator, platform, or graphics APIs. Link <code>Arcspan::Scene</code>, which publicly links <code>Arcspan::Math</code>. Hierarchies cannot be copied or moved. Create, use, and destroy them on the single scene thread.

```mermaid
classDiagram
    TransformHierarchy "1" *-- "*" Slot
    Slot *-- Transform : local
    Slot *-- Mat4 : cached world
    TransformHandle ..> TransformHierarchy : owner + index + generation
    TransformHierarchy ..> Transform : consumes value
```

### Handle allocation and invalidation

A 16-byte handle has a 64-bit hierarchy identifier, a 32-bit slot index, and a 32-bit generation. An empty handle represents no node. The explicit Boolean conversion identifies a handle that was issued, while <code>isValid()</code> checks whether it still names a live node. Handles from another hierarchy fail validation even if the index and generation match. Owner identifiers increase for the lifetime of the process and never wrap to a reused identifier. Constructing a hierarchy after exhaustion throws <code>std::length_error</code>.

```mermaid
flowchart LR
    Create --> Free{"Free slot?"}
    Free -->|yes| Reuse["Pop free slot"]
    Free -->|no| Append["Append slot"]
    Reuse --> Issue["Issue owner, index and generation"]
    Append --> Issue
    Issue --> Destroy["Destroy or clear"]
    Destroy --> Last{"Final generation?"}
    Last -->|yes| Retire["Permanently retire slot"]
    Last -->|no| Advance["Advance generation and return slot to free-list"]
    Advance --> Reuse
```

The free-list reuses the previous-sibling link of vacant slots. Vector reallocation moves slot values without changing their indices. Destroying a node advances its generation. A slot at generation <code>UINT32_MAX</code> is retired when destroyed, so old handles cannot reappear. <code>clear()</code> invalidates all live handles and rebuilds the free-list, retaining the vector allocation and generation records. Handles are identifiers for the lifetime of their hierarchy and carry no ownership.

### Slot layout

| Field group | Bytes on x64 |
| --- | ---: |
| Local <code>Transform</code> | 48 |
| Cached world <code>Mat4</code> | 64 |
| Parent, first child, next sibling, previous sibling indices | 16 |
| Previous and next dirty-list indices | 8 |
| Generation | 4 |
| Occupied, dirty, world-valid flags | 3 |
| Tail padding | 1 |
| **Total per allocated slot** | **144** |

The tests assert the slot's size and 16-byte alignment. The hierarchy object measured 56 bytes in MSVC x64 Debug and 48 bytes in Release. Reserved backing storage costs approximately <code>144 * capacity</code> bytes, plus that fixed object and allocator overhead. This includes live, free and retired slots. For capacity 10,000 the backing array accounts for 1,440,000 bytes (about 1.37 MiB). No traversal stack or per-node child container is allocated.

## Local relationships and world matrices

A root's world matrix equals its local matrix. A child's world matrix is $M_{local}M_{parentWorld}$. World matrices remain full affine values, including any shear created by rotations and nonuniform scales. This is important for the future renderer, which can use a cached matrix directly.

```mermaid
flowchart TD
    Character["Character x = 10"] --> Arm["Right arm x = 0"]
    Arm --> Hand["Right hand x = 2"]
    Hand --> Weapon["Weapon x = 1"]
    Weapon --> Muzzle["Muzzle x = 0.5"]
```

The muzzle's origin is at world X = 13.5. Each offset except the character's is expressed in its parent's local space. Several characters can be independent roots. The relationship API supports checked parent, first-child and next-sibling queries. A valid node with no relation yields an empty handle. Child enumeration follows the current sibling list. New children are inserted at the front, and traversal order can change after structural edits.

Use checked copy-out access for local transforms and explicit setters for edits. Local data is never exposed by writable reference. No-op edits with equal components skip invalidation. Checked operations reject non-finite local state or foreign and stale handles, and failed queries leave outputs unchanged. A finite local value can still overflow during world composition. The cache tracks that result and <code>tryGetWorldMatrix()</code> reports failure until an edit makes it finite.

## Dirty propagation and update order

A dirty node's descendants are all dirty. A local edit or parent change walks the affected subtree and enqueues each newly dirty node in an intrusive list. Encountering an already dirty node skips its entire subtree. Unrelated cached matrices stay valid.

```mermaid
flowchart TD
    Edit["Edit right hand"] --> Mark["Mark hand dirty"]
    Mark --> Weapon["Mark weapon dirty"]
    Weapon --> Muzzle["Mark muzzle dirty"]
    Mark -. unaffected .-> Left["Left arm cache stays valid"]
```

An explicit <code>updateWorldMatrices()</code> processes the dirty list. A world query resolves its dirty branch automatically. Starting at any dirty node, the hierarchy climbs to its highest dirty ancestor and then walks that subtree parent-first. Parent, first-child and next-sibling links provide an iterative depth-first walk. Both walks avoid recursion, and every recomputed entry is removed from the dirty list.

```mermaid
flowchart LR
    Query["Query muzzle"] --> Climb["Climb to highest dirty ancestor"]
    Climb --> Hand["Compute hand world"]
    Hand --> Weapon["Compute weapon world"]
    Weapon --> Muzzle["Compute muzzle world"]
    Muzzle --> Return["Return current cached matrix"]
```

A lazy query may refresh other descendants of the same dirty ancestor. The design keeps clean queries constant-time and avoids auxiliary storage. An explicit update with an empty queue exits immediately.

## Reparenting and destruction

<code>KeepLocal</code> retains the current local TRS. For <code>KeepWorld</code>, let the old world linear block and offset be $(A,t)$ and the new parent's be $(B,p)$. A local linear block $L$ and offset $u$ must satisfy $LB=A$ and $uB+p=t$. The hierarchy therefore computes $L=AB^{-1}$ and $u=(t-p)B^{-1}$. The latter subtracts the original offsets before applying the checked inverse linear block. Multiplying by the full float inverse would instead introduce cancellation from the rounded inverse translation $-pB^{-1}$.

The calculation uses double subtraction and accumulation, checks the final entries before narrowing to float, and explicitly sets the affine homogeneous column. It works with full affine parents, including sheared ones. The candidate still has to pass TRS decomposition and world reconstruction. Detaching uses the original world matrix as the proposed local matrix. A singular parent, an out-of-range component, a sheared local result, or an inaccurate world reconstruction causes failure. Reconstruction retains the existing row-relative bound for the linear part and the existing absolute and relative bounds for translation. The cached inputs, inverse linear block, and final local values are still floats, so lost input detail or an offset the local TRS cannot encode can still prevent a world-preserving move.

The checked inverse's entries are floats, so double accumulation alone cannot remove the rounding error already present in them. For the translation row, let $d=t-p$ and let $C$ be the checked inverse linear block. The initial estimate is $u_0=dC$. The implementation calculates the residual $r=d-u_0B$ using the original parent linear block $B$, then applies one correction $u_1=u_0+rC$ in double precision before narrowing. The original matrix measures the actual error in the equation being solved. One fixed correction reduces inverse-coefficient error while keeping the calculation constant-time. The linear rows keep their existing calculation and decomposition checks. Ill-conditioned parents, rounded inputs, and the finite precision of the final float transform still limit what can be preserved.

The hierarchy commits the parent and local value only after validation. Failed reparenting may refresh caches while checking the existing matrices, which preserves their observable values and all relationships. Reparenting to the existing parent succeeds without changing anything.

```mermaid
flowchart TD
    Request["Reparent request"] --> Validate["Validate handles and walk new ancestors"]
    Validate -->|cycle or invalid| Fail["Return false"]
    Validate -->|valid| Mode{"KeepWorld?"}
    Mode -->|no| Commit["Relink node and mark subtree dirty"]
    Mode -->|yes| Solve["Invert new parent and decompose proposed local"]
    Solve --> Check{"Reconstruction preserves world?"}
    Check -->|yes| Commit
    Check -->|no| Fail
```

The ancestor walk rejects self-parenting and parenting to a descendant. <code>destroySubtree()</code> unlinks the root from its sibling list and visits all descendants iteratively. It invalidates each handle and recycles the slot or retires it at generation exhaustion. Children are destroyed with the subtree. Destroying an invalid or previously destroyed handle returns false.

## Complexity and safety

Let $s$ be the affected subtree size, $d$ the ancestor depth, $k$ the number of dirty nodes recomputed, and $n$ the number of slots created so far.

| Operation | Time |
| --- | --- |
| Handle validation, local copy-out, relationship step, clean world query | $O(1)$ |
| Create | Amortized $O(1)$, with $O(n)$ worst case for vector growth |
| Local edit | $O(s)$ worst case, $O(1)$ when the node was already dirty |
| Dirty query | $O(d+k)$, including refresh of the highest dirty ancestor's subtree |
| Full update | $O(k)$ for dirty nodes, $O(1)$ when clean |
| KeepLocal reparent | $O(d+s)$ |
| KeepWorld reparent | Ancestor and invalidation costs plus any lazy updates for source and destination, and constant-size matrix work |
| Destroy subtree | $O(s)$ |
| Clear | $O(n)$, retaining allocation |

Relationship edits and normal traversal allocate no storage. <code>create()</code> appends any required slot before attaching it, so allocation failure leaves the forest intact. <code>reserve()</code> and <code>create()</code> propagate allocation exceptions. Invalid create arguments or an exhausted slot index return an empty handle. <code>reserve()</code> rejects requests outside the index range with <code>std::length_error</code>.

## Example

Compile as C++23 and link <code>Arcspan::Scene</code>.

```cpp
#include <Arcspan/Scene/TransformHierarchy.h>

int main()
{
    using namespace Arcspan::Math;
    using namespace Arcspan::Scene;

    TransformHierarchy scene;
    const auto character = scene.create(Transform(Vec3(10, 0, 0)));
    const auto arm = scene.create({}, character);
    const auto hand = scene.create(Transform(Vec3(2, 0, 0)), arm);
    const auto weapon = scene.create(Transform(Vec3(1, 0, 0)), hand);
    const auto muzzle = scene.create(Transform(Vec3(0.5f, 0, 0)), weapon);
    if (!muzzle)
        return 1;

    scene.updateWorldMatrices();
    Mat4 muzzleWorld;
    if (!scene.tryGetWorldMatrix(muzzle, muzzleWorld) || muzzleWorld.m12() != 13.5f)
        return 2;
    if (!scene.detach(weapon, ReparentMode::KeepWorld))
        return 3;
    if (!scene.destroySubtree(character) || !scene.tryGetWorldMatrix(muzzle, muzzleWorld))
        return 4;
    return muzzleWorld.m12() == 13.5f ? 0 : 5;
}
```

## Validation and future integration

The 19 Scene cases compare 10,000 randomized scene mutations with world matrices independently recomputed from ancestor chains and verify 10,000 KeepWorld reparentings between uniform-scale parents. A deterministic sweep verifies 5,120 exactly representable relative translations and world matrices, alongside cases for negative scales, each translation axis, sheared parents, and failure preservation. Stress tests exercise wide lists, 10,000-node chains, multiple roots, reallocation, clearing and slot reuse, and generation retirement. A separate MSVC Debug CRT probe found no outstanding allocations after five cycles of building and destroying a 10,000-node subtree and reusing its slots. See the [math guide](Math.md#10-testing-and-validation) for the verified totals.

Future ECS integration can store handles as references to scene-owned nodes. Future rendering can consume world matrices, and animation can use local transform interpolation before a hierarchy update. Bone palettes, entity ownership, concurrent hierarchy updates, and synchronization of world-matrix reads require separate designs.
