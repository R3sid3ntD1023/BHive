#include "BehaviorTreeComponent.h"
#include "runtime/GameObject.h"
#include "ai/Nodes.h"

namespace BHive
{
	void BehaviorTreeAsset::Save(cereal::BinaryOutputArchive &ar) const
	{
		ar(BlackboardKeys, Root, Nodes);
	}

	void BehaviorTreeAsset::Load(cereal::BinaryInputArchive &ar)
	{
		ar(BlackboardKeys, Root, Nodes);
	}

	void BehaviorTreeComponent::Begin()
	{
		Component::Begin();

		if (TreeAsset)
		{
			mContext.self = GetOwner();
			Build(*TreeAsset.Get());
		}
	}

	void BehaviorTreeComponent::End()
	{
		Component::End();

		mBehaviorTree.reset();
	}

	void BehaviorTreeComponent::Update(float dt)
	{
		if (mBehaviorTree)
		{
			mContext.deltaTime = dt;
			mBehaviorTree->Tick(mContext);
		}
	}

	void BehaviorTreeComponent::Save(cereal::BinaryOutputArchive &ar) const
	{
		Component::Save(ar);
		ar(TreeAsset);
	}

	void BehaviorTreeComponent::Load(cereal::BinaryInputArchive &ar)
	{
		Component::Load(ar);
		ar(TreeAsset);
	}

	void BehaviorTreeComponent::Build(const BehaviorTreeAsset &asset)
	{
		mBehaviorTree = CreateRef<BehaviorTree>();

		for (auto &key : asset.BlackboardKeys)
		{
			mContext.blackboard.Add(key);
		}

		std::unordered_map<UUID, Node *> runtimeNodes;

		LOG_INFO("Fetching Nodes from asset!");

		// add runtime nodes
		for (auto &node : asset.Nodes)
		{
			auto type = rttr::type::get_by_name(node.Type);
			if (!type)
				continue;

			auto instance = type.create().get_value<Ref<Node>>();
			if (!instance)
				continue;

			instance->Serialize(node.Properties);
			mBehaviorTree->AddNode(instance);
			runtimeNodes.emplace(node.ID, instance.get());
		}

		LOG_INFO("Setting up children");

		// setup children
		for (auto &node : asset.Nodes)
		{
			if (!runtimeNodes.contains(node.ID))
				continue;

			auto instance = runtimeNodes.at(node.ID);

			for (auto &child : node.Children)
			{
				if (!runtimeNodes.contains(child))
					continue;

				auto c = runtimeNodes.at(child);

				if (auto comp = Cast<CompositeNode>(instance); comp)
				{
					comp->AddChild(c);
				}
				else if (auto comp = Cast<Decorator>(instance); comp)
				{
					comp->SetChild(c);
				}
			}
		}

		if (auto root = asset.Root; root)
		{
			auto n = runtimeNodes.at(root);
			mBehaviorTree->SetRoot(n);
			mBehaviorTree->Print(n);
		}
	}

	REFLECT(BehaviorTreeComponent)
	{
		BEGIN_REFLECT(BehaviorTreeComponent) REFLECT_CONSTRUCTOR() REFLECT_PROPERTY(TreeAsset) COMPONENT_IMPL();
	}

} // namespace BHive