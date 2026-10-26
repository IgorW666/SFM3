#pragma once

#include "ITraversalStrategy.h"

/// Chooses the next view dynamically.
///
/// Unlike DFS or BFS, this traversal does not follow
/// a fixed order. Every call to Next() evaluates the
/// current reconstruction state and selects the most
/// promising view.
class IncrementalTraversal : public ITraversalStrategy
{
public:

    void Initialize(
        const ViewGraph& graph,
        ReconstructionState& state) override;

    std::optional<ViewId> Next() override;

private:

    const ViewGraph* m_graph = nullptr;
    ReconstructionState* m_state = nullptr;
};