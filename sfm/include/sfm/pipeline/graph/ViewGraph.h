#pragma once

#include <vector>
#include <cstdint>

using ViewId = std::uint32_t;

/// Represents a connection between two views.
struct ViewEdge
{
    ViewId Target;

    // Number of verified matches between the views.
    std::size_t InlierCount = 0;

    // Generic quality score (optional).
    float Score = 0.0f;
};

/// Represents one image/view in the graph.
struct ViewNode
{
    ViewId Id;

    // Adjacency list.
    std::vector<ViewEdge> Neighbors;
};

/// Stores the connectivity between all images.
///
/// This class contains no reconstruction logic.
/// It simply answers questions like:
/// - What views exist?
/// - Which views are connected?
/// - How strong are those connections?
class ViewGraph
{
public:
    const ViewNode& GetNode(ViewId id) const;
    ViewNode& GetNode(ViewId id);

    const std::vector<ViewNode>& GetNodes() const;
    std::vector<ViewNode>& GetNodes();

    void AddNode(ViewId id);

    void AddEdge(
        ViewId from,
        ViewId to,
        std::size_t inliers,
        float score);

private:
    std::vector<ViewNode> m_nodes;
};