#include "RenderScene.h"
#include "../Gameplay/RenderStates.h"

void RenderScene::InitViews()
{
	Views.clear();
	for (const CameraRenderStates* RenderState : Cameras)
	{
		RenderView NewView;
		NewView.View = RenderState->GetViewMatrix();
		NewView.Projection = RenderState->GetProjectionMatrix();
		NewView.ViewProjection = RenderState->GetViewProjectionMatrix();

		Views.push_back(std::move(NewView));
	}
}