#pragma once

#include <queue>

#include "ITraversalStrategy.h"

/// Breadth-first traversal.
class BFSTraversal : public ITraversalStrategy
{
public:

    void Initialize(
        const ViewGraph& graph,
        ReconstructionState& state) override;

    std::optional<ViewId> Next() override;

private:

    const ViewGraph* m_graph = nullptr;
    ReconstructionState* m_state = nullptr;

    std::queue<ViewId> m_queue;
};