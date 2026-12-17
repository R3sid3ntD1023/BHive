#pragma once

#include "editorwindows/TAssetEditor.h"
#include "runtime/animation/anim_graph/AnimGraph.h"

namespace BHive
{
	class AnimationGraph;

	class AnimGraphEditor : public TAssetEditor<AnimGraph>
	{
	public:
		AnimGraphEditor() = default;

		void OnUpdateContent() override;

		void OnSetContext(Ref<AnimGraph> asset);

	private:
		void DrawNodeList();
		void DrawEditorWindow();

		Ref<AnimationGraph> mAnimationGraph;
	};

} // namespace BHive