#pragma once

#include <optional>

#include "ViewGraph.h"
#include "ReconstructionState.h"

/// Interface implemented by every traversal algorithm.
///
/// A traversal strategy decides which view should
/// be reconstructed next.
///
/// The strategy owns whatever temporary data it needs
/// (queue, stack, priority queue, etc.).
class ITraversalStrategy
{
public:

    virtual ~ITraversalStrategy() = default;

    /// Called once before traversal begins.
    virtual void Initialize(
        const ViewGraph& graph,
        ReconstructionState& state) = 0;

    /// Returns the next view to reconstruct.
    ///
    /// Returning std::nullopt means traversal is finished.
    virtual std::optional<ViewId> Next() = 0;
};