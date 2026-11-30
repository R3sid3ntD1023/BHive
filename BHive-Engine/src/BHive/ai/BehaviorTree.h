#pragma once

#include "Blackboard.h"
#include "Node.h"

namespace BHive
{

	// A behavior tree that manages AI nodes and executes them based on the AI context.
	class BHIVE_API BehaviorTree
	{
	public:
		Node::State Tick(AIContext &ctx);

		void SetRoot(Node *node);

		template <typename T>
		T *AddNode()
		{
			std::shared_ptr<T> node = std::make_shared<T>();
			nodes.push_back(node);
			return static_cast<T *>(nodes.back().get());
		}

		void AddNode(Ref<Node> node) { nodes.push_back(node); }

		void Print(Node *node, int indent = 0);

		Node::State GetStatus() const { return status; }

	private:
		std::vector<std::shared_ptr<Node>> nodes;

		Node::State status = Node::State::Running;

		Node *root = nullptr;
	};
} // namespace BHive