#pragma once

#include <stack>

#include "ITraversalStrategy.h"

/// Depth-first traversal.
class DFSTraversal : public ITraversalStrategy
{
public:

    void Initialize(
        const ViewGraph& graph,
        ReconstructionState& state) override;

    std::optional<ViewId> Next() override;

private:

    const ViewGraph* m_graph = nullptr;
    ReconstructionState* m_state = nullptr;

    std::stack<ViewId> m_stack;
};