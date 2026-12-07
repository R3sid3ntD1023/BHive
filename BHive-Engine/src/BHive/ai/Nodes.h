#pragma once

#include "EnvQuery.h"
#include "Node.h"
#include "PathFinder.h"

namespace BHive
{

	class Decorator : public Node
	{
	public:
		virtual ~Decorator() = default;

		void SetChild(Node *node) { mChild = node; }

		Node *GetChild() const { return mChild; }

		void Abort() override
		{
			Node::Abort();
			if (mChild)
				mChild->Abort();
		}

	private:
		Node *mChild = nullptr;
	};

	class CompositeNode : public Node
	{
	public:
		virtual ~CompositeNode() = default;

		void AddChild(Node *child) { mChildren.push_back(child); }

		std::vector<Node *> &GetChildren() { return mChildren; }

		void Abort() override
		{
			Node::Abort();
			for (Node *child : mChildren)
				child->Abort();
		}

	private:
		std::vector<Node *> mChildren;
	};

	class Root : public Decorator
	{
	public:
		Node::State OnExecute(AIContext &ctx) override;

		REFLECTABLEV(Node)
	};

	REFLECT_EXTERN(Root)

	class Repeat : public Decorator
	{
	public:
		virtual ~Repeat() = default;

		Node::State OnExecute(AIContext &ctx) override;

		REFLECTABLEV(Node)
	};

	REFLECT_EXTERN(Repeat)

	class Sequence : public CompositeNode
	{
	public:
		virtual ~Sequence() = default;

		Node::State OnExecute(AIContext &ctx) override;

		REFLECTABLEV(Node)
	};

	REFLECT_EXTERN(Sequence)

	// Runs children in order and remembers the one that is still Running, so later children are not re-evaluated
	// every tick (unlike Sequence, which restarts from the first child each tick). Aborting resets it.
	class MemSequence : public CompositeNode
	{
	public:
		virtual ~MemSequence() = default;

		void OnStart(AIContext &) override { mIndex = 0; }
		Node::State OnExecute(AIContext &ctx) override;
		void Abort() override
		{
			CompositeNode::Abort();
			mIndex = 0;
		}

		REFLECTABLEV(Node)

	private:
		size_t mIndex = 0;
	};

	REFLECT_EXTERN(MemSequence)

	// Picks the first child that does not fail. A child that was Running and loses to a higher-priority one is aborted.
	class Selector : public CompositeNode
	{
	public:
		virtual ~Selector() = default;

		Node::State OnExecute(AIContext &ctx) override;
		void Abort() override
		{
			CompositeNode::Abort();
			mActive = kNone;
		}

		REFLECTABLEV(Node)

	private:
		static constexpr size_t kNone = static_cast<size_t>(-1);
		size_t mActive = kNone;
	};

	REFLECT_EXTERN(Selector)

	// Waits for duration +/- deviation seconds (standing still), then succeeds.
	class Wait : public Node
	{
	public:
		float Duration = 1.0f;
		float Deviation = 0.0f;

		void OnStart(AIContext &ctx) override;
		Node::State OnExecute(AIContext &ctx) override;
		void Serialize(const SerializedProperties &props) override
		{
			Node::Serialize(props);
			props.TryGetPropertyValue("Duration", Duration);
			props.TryGetPropertyValue("Deviation", Deviation);
		}

		REFLECTABLEV(Node)

	private:
		float mRemaining = 0.0f;
	};

	REFLECT_EXTERN(Wait)

	// Runs an EnvQuery and writes the winning location (and optional data pointer) to the blackboard.
	// The keys must already exist on the blackboard. Fails when the query finds nothing.
	class RunEnvQuery : public Node
	{
	public:
		EnvQuery Query;
		std::string LocationKey;   // glm::vec3
		std::string DataKey;	   // void*, optional
		bool SkipIfSet = false;	   // keep a previous result instead of querying again
		float FailCooldown = 0.0f; // after a failed query, fail fast for this many seconds instead of re-running it

		Node::State OnExecute(AIContext &ctx) override;

		REFLECTABLEV(Node)

	private:
		float mCooldown = 0.0f;
	};

	REFLECT_EXTERN(RunEnvQuery)

	class Inverter : public Decorator
	{
	public:
		virtual ~Inverter() = default;

		Node::State OnExecute(AIContext &ctx) override;

		REFLECTABLEV(Node)
	};

	REFLECT_EXTERN(Inverter)

	class BHIVE_API Conditional : public Node
	{
	public:
		virtual ~Conditional() = default;

		Node::State OnExecute(AIContext &ctx) override;

		virtual bool GetConditional(AIContext &ctx) = 0;

		REFLECTABLEV(Node)
	};

	class BHIVE_API Action : public Node
	{
	public:
		virtual ~Action() = default;

		Node::State OnExecute(AIContext &ctx) override;

		virtual Node::State GetAction(AIContext &ctx) = 0;

		REFLECTABLEV(Node)
	};

	struct BHIVE_API MoveTo : public Node
	{
		std::string Target;
		float Speed = 0.0f;
		float StopDistance = 1.0f;
		float RepathInterval = 0.5f;
		float RepathTargetDistance = 2.0f;
		float FailCooldown = 1.0f;

		void OnStart(AIContext &ctx) override;

		Node::State OnExecute(AIContext &ctx) override;

		REFLECTABLEV(Node)

	public:
		void Serialize(const SerializedProperties &props)
		{
			Node::Serialize(props);

			props.TryGetPropertyValue("Target", Target);
			props.TryGetPropertyValue("Speed", Speed);
			props.TryGetPropertyValue("StopDistance", StopDistance);
			props.TryGetPropertyValue("RepathInterval", RepathInterval);
			props.TryGetPropertyValue("RepathTargetDistance", RepathTargetDistance);
			props.TryGetPropertyValue("FailCooldown", FailCooldown);
		};

	private:
		PathFinder::Path mPath;
		int mCurrentNodeIndex = -1;

		bool Repath(AIContext &ctx);
		glm::vec3 mTargetPosition{0.0f};
		float mSinceLastRepath = 0.0f;
		float mCooldown = 0.0f;
		glm::vec3 mProgressPos{0.0f};
		float mStuckTime = 0.0f;
	};

	REFLECT_EXTERN(MoveTo)

	struct FindRandomReachablePoint : public Node
	{
		std::string Target;
		float Radius = 100.0f;

		Node::State OnExecute(AIContext &ctx) override;

		void Serialize(const SerializedProperties &props)
		{
			Node::Serialize(props);

			props.TryGetPropertyValue("Target", Target);
			props.TryGetPropertyValue("Radius", Radius);
		};

		REFLECTABLEV(Node)
	};

	REFLECT_EXTERN(FindRandomReachablePoint)
} // namespace BHive