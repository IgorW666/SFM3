#pragma once

#include <unordered_set>
#include <cstdint>

using ViewId = std::uint32_t;

/// Represents the current progress of reconstruction.
///
/// This class grows as the reconstruction proceeds.
/// Traversal strategies inspect it to decide what
/// should happen next.
class ReconstructionState
{
public:

    bool IsReconstructed(ViewId id) const;

    void MarkReconstructed(ViewId id);

    const std::unordered_set<ViewId>& ReconstructedViews() const;

private:

    std::unordered_set<ViewId> m_reconstructedViews;
};