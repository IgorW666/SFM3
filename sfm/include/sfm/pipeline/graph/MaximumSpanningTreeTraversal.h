#pragma once

#include <vector>

#include "ITraversalStrategy.h"

/// Traverses views according to a maximum spanning tree.
///
/// The tree is built during Initialize().
class MaximumSpanningTreeTraversal : public ITraversalStrategy
{
public:

    void Initialize(
        const ViewGraph& graph,
        ReconstructionState& state) override;

    std::optional<ViewId> Next() override;

private:

    const ViewGraph* m_graph = nullptr;
    ReconstructionState* m_state = nullptr;

    // Traversal order after the MST has been built.
    std::vector<ViewId> m_order;

    std::size_t m_current = 0;
};