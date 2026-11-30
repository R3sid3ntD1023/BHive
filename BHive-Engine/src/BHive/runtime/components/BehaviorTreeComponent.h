#include "runtime/Component.h"
#include "asset/Asset.h"
#include "asset/AssetHandle.h"
#include "ai/BehaviorTree.h"
#include "core/UUID.h"
#include "runtime/ITickable.h"

namespace BHive
{
	struct BHIVE_API BehaviorTreeAsset : public Asset
	{
		struct NodeDesc
		{
			std::string Type;
			UUID ID;
			std::vector<UUID> Children;
			SerializedProperties Properties;

			template <typename Ar>
			void Serialize(Ar &ar)
			{
				ar(MAKE_NVP(Type), MAKE_NVP(ID), MAKE_NVP(Children), MAKE_NVP(Properties));
			}
		};

		void Save(cereal::BinaryOutputArchive &ar) const override;

		void Load(cereal::BinaryInputArchive &ar) override;

		template <typename Ar>
		void Serialize(Ar &ar)
		{
			ar(MAKE_NVP(BlackboardKeys), MAKE_NVP(Root), MAKE_NVP(Nodes));
		}

		std::vector<std::string> BlackboardKeys;
		UUID Root;
		std::vector<NodeDesc> Nodes;
	};

	struct BHIVE_API BehaviorTreeComponent : public Component, public ITickable
	{
		BehaviorTreeComponent() = default;

		AssetHandle<BehaviorTreeAsset> TreeAsset;

		void Begin() override;

		void End() override;

		void Update(float dt) override;

		void Save(cereal::BinaryOutputArchive &ar) const override;

		void Load(cereal::BinaryInputArchive &ar) override;

		Ref<BehaviorTree> GetTreeInstance() const { return mBehaviorTree; }

		REFLECTABLEV(Component)

	private:
		void Build(const BehaviorTreeAsset &asset);

	private:
		Ref<BehaviorTree> mBehaviorTree;
		AIContext mContext;
	};

	REFLECT_EXTERN(BehaviorTreeComponent)
} // namespace BHive