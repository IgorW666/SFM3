#pragma once

#include <vector>

#include "ITraversalStrategy.h"

/// Traverses a predefined sequence of views.
///
/// Useful when the order is known beforehand.
class SequenceTraversal : public ITraversalStrategy
{
public:

    explicit SequenceTraversal(
        std::vector<ViewId> sequence);

    void Initialize(
        const ViewGraph& graph,
        ReconstructionState& state) override;

    std::optional<ViewId> Next() override;

private:

    const ViewGraph* m_graph = nullptr;
    ReconstructionState* m_state = nullptr;

    std::vector<ViewId> m_sequence;

    std::size_t m_current = 0;
};