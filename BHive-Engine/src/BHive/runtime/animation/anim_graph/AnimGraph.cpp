#include "AnimGraph.h"
#include "nodes/AnimGraphNodeBase.h"

namespace BHive
{
	AnimGraph::AnimGraph(AssetHandle<Skeleton> skeleton)
		: mSkeleton(skeleton)
	{
	}

	void AnimGraph::add_node(const Ref<AnimGraphNodeBase> &node)
	{
		node->mParentGraph = this;
		mNodes.emplace(node->GetID(), node);
	}

	void AnimGraph::remove_node(const UUID &node_id)
	{
		mNodes.erase(node_id);
	}

	template <typename Ar>
	void AnimGraph::Serialize(Ar &ar)
	{
		Asset::SerializeBase(ar);
		ar(MAKE_NVP(mSkeleton));
		ar(MAKE_NVP(mBlackBoard));

		if constexpr (Ar::is_loading::value)
		{
			size_t num_nodes = 0;
			ar(MAKE_NVP(num_nodes));
			for (size_t i{}; i < num_nodes; i++)
			{
				UUID node_id = NullID;
				rttr::type node_type = InvalidType;
				ar(MAKE_NVP(node_id), MAKE_NVP(node_type));

				auto node = node_type.create().get_value<Ref<AnimGraphNodeBase>>();
				if (node)
				{
					const auto nodeName = std::string("Node") + std::to_string(i);
					ar(cereal::make_nvp(nodeName.c_str(), *node));
					add_node(node);
				}
			}
		}
		else
		{
			size_t num_nodes = mNodes.size();
			ar(MAKE_NVP(num_nodes));
			size_t i = 0;
			for (const auto &[id, node] : mNodes)
			{
				rttr::type node_type = node->get_type();
				ar(MAKE_NVP(id), MAKE_NVP(node_type));
				const auto nodeName = std::string("Node") + std::to_string(i);
				ar(cereal::make_nvp(nodeName.c_str(), *node));
				i++;
			}
		}
	}

	REFLECT(AnimGraph)
	{
		BEGIN_REFLECT(AnimGraph)
		REFLECT_CONSTRUCTOR()
		REFLECT_PROPERTY_READ_ONLY("Skeleton", mSkeleton)
		REFLECT_PROPERTY("BlackBoard", mBlackBoard);
	}
} // namespace BHive

REGISTER_ASSET_SERIALIZER(BHive::AnimGraph)