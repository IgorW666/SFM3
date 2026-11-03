#include <sfm/pipeline/graph/ViewGraph.h>
#include <stdexcept> // 

const ViewNode& ViewGraph::GetNode(ViewId id) const
{
	for (const auto& node : m_nodes)
	{
		if (node.Id == id)
		{
			return node;
		}
	}
	throw std::out_of_range("ViewNode with given id not found");
}

ViewNode& ViewGraph::GetNode(ViewId id)
{
	for (auto& node : m_nodes)
	{
		if (node.Id == id)
		{
			return node;
		}
	}
	throw std::out_of_range("ViewNode with given id not found");
}

const std::vector<ViewNode>& ViewGraph::GetNodes() const
{
	return m_nodes;
}

std::vector<ViewNode>& ViewGraph::GetNodes()
{
	return m_nodes;
}

void ViewGraph::AddNode(ViewId id)
{
	// Check if node already exists
	for (const auto& node : m_nodes)
	{
		if (node.Id == id)
		{
			return;
		}
	}
	m_nodes.push_back(ViewNode{ id, std::vector<ViewEdge>{} });
}

void ViewGraph::AddEdge(ViewId from, ViewId to, std::size_t inliers, float score)
{
	// Find source node
	ViewNode* fromNode = nullptr;

	for (auto& node : m_nodes)
	{
		if (node.Id == from)
		{
			fromNode = &node;
			break;
		}
	}

	if (fromNode == nullptr)
	{
		throw std::out_of_range("Source node not found");
	}

	// Check if edge already exists
	for (auto& edge : fromNode->Neighbors)
	{
		if (edge.Target == to)
		{
			// Update existing edge
			edge.InlierCount = inliers;
			edge.Score = score;
			return;
		}
	}

	// Add new edge
	fromNode->Neighbors.push_back(ViewEdge{ to, inliers, score });
}