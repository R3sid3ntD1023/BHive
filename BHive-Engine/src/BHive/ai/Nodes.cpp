#include "Nodes.h"
#include "runtime/GameObject.h"
#include "runtime/components/PhysicsComponent.h"
#include "runtime/World.h"

namespace BHive
{
	Node::State Sequence::OnExecute(AIContext &ctx)
	{
		int currentChild = 0;
		for (Node *child : GetChildren())
		{
			Node::State status = child->Execute(ctx);
			switch (status)
			{
			case Node::State::Success:
				currentChild++;
				continue;
			case Node::State::Failure:
				return Node::State::Failure;
			case Node::State::Running:
				return Node::State::Running;
			}
		}
		return currentChild == GetChildren().size() ? Node::State::Success : Node::State::Running;
	}

	Node::State Selector::OnExecute(AIContext &ctx)
	{
		auto &children = GetChildren();
		for (size_t i = 0; i < children.size(); ++i)
		{
			const Node::State status = children[i]->Execute(ctx);
			if (status == Node::State::Failure)
				continue;

			if (mActive != kNone && mActive != i)
				children[mActive]->Abort();
			mActive = status == Node::State::Running ? i : kNone;
			return status;
		}

		if (mActive != kNone)
			children[mActive]->Abort();
		mActive = kNone;
		return Node::State::Failure;
	}

	Node::State MemSequence::OnExecute(AIContext &ctx)
	{
		auto &children = GetChildren();
		while (mIndex < children.size())
		{
			const Node::State status = children[mIndex]->Execute(ctx);
			if (status == Node::State::Running)
				return Node::State::Running;
			if (status == Node::State::Failure)
			{
				mIndex = 0;
				return Node::State::Failure;
			}
			++mIndex;
		}
		mIndex = 0;
		return Node::State::Success;
	}

	void Wait::OnStart(AIContext &ctx)
	{
		const float jitter = Deviation * (2.0f * static_cast<float>(std::rand() % 1001) / 1000.0f - 1.0f);
		mRemaining = std::max(0.0f, Duration + jitter);
		if (auto *body = ctx.self->GetComponent<PhysicsComponent>())
			body->SetVelocity(0, 0);
	}

	Node::State Wait::OnExecute(AIContext &ctx)
	{
		mRemaining -= ctx.deltaTime;
		return mRemaining <= 0.0f ? Node::State::Success : Node::State::Running;
	}

	Node::State RunEnvQuery::OnExecute(AIContext &ctx)
	{
		if (SkipIfSet && ctx.blackboard.IsSet(LocationKey))
			return Node::State::Success;

		mCooldown -= ctx.deltaTime;
		if (mCooldown > 0.0f)
			return Node::State::Failure;

		EnvQueryItem best;
		if (!Query.Run(ctx, best))
		{
			mCooldown = FailCooldown;
			return Node::State::Failure;
		}

		ctx.blackboard.Set<glm::vec3>(LocationKey, best.location);
		if (!DataKey.empty())
			ctx.blackboard.Set<void *>(DataKey, best.data);
		return Node::State::Success;
	}

	Node::State Inverter::OnExecute(AIContext &ctx)
	{
		auto c = GetChild();
		if (c)
		{
			Node::State status = c->Execute(ctx);
			if (status == Node::State::Success)
				return Node::State::Failure;
			if (status == Node::State::Failure)
				return Node::State::Success;
			return status;
		}
		return Node::State::Failure;
	}

	Node::State Conditional::OnExecute(AIContext &ctx)
	{
		if (condition)
			return condition(ctx) ? Node::State::Success : Node::State::Failure;
		return Node::State::Failure;
	}

	Node::State Action::OnExecute(AIContext &ctx)
	{
		if (mAction)
			return mAction(ctx);
		return Node::State::Failure;
	}

	void MoveTo::OnStart(AIContext &ctx)
	{
		mPath.clear();
		mCurrentNodeIndex = -1;
		mSinceLastRepath = 0.0f;
		mCooldown = 0.0f;
		mStuckTime = 0.0f;
		mProgressPos = ctx.self->GetWorldTransform().Translation;

		Repath(ctx);
	}

	Node::State MoveTo::OnExecute(AIContext &ctx)
	{
		mSinceLastRepath += ctx.deltaTime;
		mCooldown = std::max(0.0f, mCooldown - ctx.deltaTime);

		if (!ctx.blackboard.IsSet(Target))
		{
			mPath.clear();
			mCurrentNodeIndex = -1;
			if (auto *body = ctx.self->GetComponent<PhysicsComponent>())
				body->SetVelocity(0, 0);
			return Node::State::Failure;
		}

		auto target = ctx.blackboard.Get<glm::vec3>(Target);
		auto body = ctx.self->GetComponent<PhysicsComponent>();
		auto transform = ctx.self->GetWorldTransform();
		auto world = ctx.self->GetWorld();
		auto &grid = world->GetNavigationSystem().GetGrid();

		// Give up when wedged against geometry (e.g. a tree corner) so the tree can pick a new goal.
		mStuckTime += ctx.deltaTime;
		if (glm::distance(transform.Translation, mProgressPos) > 0.5f)
		{
			mProgressPos = transform.Translation;
			mStuckTime = 0.0f;
		}
		else if (mStuckTime > 2.0f)
		{
			body->SetVelocity(0, 0);
			ctx.blackboard.Clear(Target);
			mPath.clear();
			mCurrentNodeIndex = -1;
			return Node::State::Failure;
		}

		bool targetMoved = glm::distance(target, mTargetPosition) > RepathTargetDistance;
		bool stale = mSinceLastRepath > RepathInterval;

		// Only repath for a moved target; periodic repaths of a static target just burn CPU.
		if (mCooldown <= 0.0f && (mPath.empty() || (stale && targetMoved)))
		{
			if (!Repath(ctx) && mPath.empty())
				return Node::State::Failure;
		}

		glm::vec3 moveTarget = target;
		float waypointRadius = 0.5f; // Example radius for the waypoint

		if (mCurrentNodeIndex >= 0)
		{
			const auto &gridPos = mPath[mCurrentNodeIndex];
			moveTarget = grid.GridToWorld(gridPos.x, gridPos.y);
			waypointRadius = grid.CellSize * 0.5f;
		}

		auto dir = moveTarget - transform.Translation;
		dir.y = 0.0f;

		float distance = glm::length(dir);

		if (distance < waypointRadius + StopDistance)
		{
			++mCurrentNodeIndex;

			if (mCurrentNodeIndex >= int(mPath.size()))
			{
				body->SetVelocity(0, 0);

				ctx.blackboard.Clear(Target);
				mCurrentNodeIndex = -1;
				mPath.clear();
				return Node::State::Success;
			}

			const auto &nextGridPos = mPath[mCurrentNodeIndex];
			moveTarget = grid.GridToWorld(nextGridPos.x, nextGridPos.y);
			waypointRadius = grid.CellSize * 0.5f;

			dir = moveTarget - transform.Translation;
			dir.y = 0.0f;
			distance = glm::length(dir);
		}

		if (distance < 1e-4f)
			return Node::State::Running;

		dir /= distance;

		glm::vec3 nextPosition = ctx.self->GetWorldTransform().Translation + dir * Speed;
		auto gridPos = grid.WorldToGrid(nextPosition);

		if (!grid.IsWalkable(gridPos.x, gridPos.y))
		{
			body->SetVelocity(0, 0);

			if (mCooldown <= 0.0f && Repath(ctx))
			{
				return Node::State::Running;
			}

			ctx.blackboard.Clear(Target);
			mPath.clear();
			mCurrentNodeIndex = -1;
			return Node::State::Failure;
		}

		body->SetVelocity(dir.x * Speed, dir.z * Speed);

		auto quat = glm::angleAxis(std::atan2(-dir.x, -dir.z), glm::vec3(0, 1, 0));
		body->SetRotation(glm::degrees(glm::eulerAngles(quat)));

		return Node::State::Running;
	}

	bool MoveTo::Repath(AIContext &ctx)
	{
		auto world = ctx.self->GetWorld();
		auto &grid = world->GetNavigationSystem().GetGrid();

		if (!ctx.blackboard.IsSet(Target))
			return false;

		auto target = ctx.blackboard.Get<glm::vec3>(Target);

		PathFinder pf(grid);
		auto path = pf.FindPath(grid.WorldToGrid(ctx.self->GetWorldTransform().Translation), grid.WorldToGrid(target));

		mSinceLastRepath = 0.0f;
		mTargetPosition = target;
		if (path.empty())
		{
			mCooldown = FailCooldown;
			return false;
		}

		mPath = std::move(path);
		mCurrentNodeIndex = 0;
		mCooldown = RepathInterval; // successful repaths are rate-limited too, otherwise a blocked step repaths every frame
		return true;
	}

	Node::State FindRandomReachablePoint::OnExecute(AIContext &ctx)
	{
		auto world = ctx.self->GetWorld();
		auto &grid = world->GetNavigationSystem().GetGrid();
		auto center = ctx.self->GetWorldTransform().Translation;
		glm::vec3 point = {0, 0, 0};

		static thread_local std::mt19937 gen{std::random_device{}()};

		if (grid.Width > 0)
		{
			if (grid.RandomReachablePoint(ctx.self->GetWorldTransform().Translation, Radius, 8.0f, gen, point))
			{
				ctx.blackboard.Set<glm::vec3>(Target, point);
				return Node::State::Success;
			}
		}

		std::uniform_real_distribution<float> distX(center.x - Radius, center.x + Radius);
		std::uniform_real_distribution<float> distZ(center.z - Radius, center.z + Radius);

		for (int attempt = 0; attempt < 100; ++attempt)
		{
			const float x = distX(gen);
			const float z = distZ(gen);
			if (grid.IsWalkable(x, z))
			{
				point = grid.GridToWorld(x, z);
				return Node::State::Success;
			}
		}
		return Node::State::Failure;
	}

	Node::State Repeat::OnExecute(AIContext &ctx)
	{
		auto child = GetChild();
		if (child)
		{
			child->Execute(ctx);
			return Node::State::Running;
		}
		return Node::State::Failure;
	}

	Node::State Root::OnExecute(AIContext &ctx)
	{
		auto child = GetChild();
		if (child)
			return child->Execute(ctx);
		return Node::State::Failure;
	}

#define REFLECT_NODE(cls)                         \
	REFLECT(cls)                                  \
	{                                             \
		BEGIN_REFLECT(cls) REFLECT_CONSTRUCTOR(); \
	};

	REFLECT_NODE(Root)
	REFLECT_NODE(Repeat)
	REFLECT_NODE(Sequence)
	REFLECT_NODE(MemSequence)
	REFLECT_NODE(Selector)
	REFLECT_NODE(Wait)
	REFLECT_NODE(RunEnvQuery)
	REFLECT_NODE(Inverter)
	REFLECT_NODE(MoveTo)
	REFLECT_NODE(FindRandomReachablePoint)

} // namespace BHive