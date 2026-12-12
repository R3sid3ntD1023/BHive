#include "asset/AssetSerializer.h"
#include "asset/AssetMetaData.h"
#include "core/Window.h"
#include "core/WindowInput.h"
#include "core/layers/ImGuiLayer.h"
#include "gfx/RenderCommand.h"
#include "core/platform/Platform.h"
#include <GLFW/glfw3.h>

using namespace BHive;

enum Errors
{
	INVALID_INPUT,
	INVALID_META_DATA,
	INVALID_TYPE,
	INVALID_ASSET
};

void Draw(Window &);
void AddFile(const std::filesystem::path &fileName);

struct FFileData
{
	std::filesystem::path SourceDirectory;
	std::string Name;
	std::filesystem::path Path;
	FAssetMetaData MetaData;
	bool JSON = false;
};

static std::vector<FFileData> sInputs;
static std::vector<std::string> sDlls;

int main(int argc, char *argv[])
{
	Log::Init("AssetConverter.txt");

	RenderCommand::Init(RendererAPI::Opengl);
	Window::Init();

	FWindowProperties props{};
	props.Size = {400, 400};
	props.Title = "Asset Converter";
	Ref<Window> window = CreateRef<Window>(props);
	auto native = window->GetNative();

	glfwSetDropCallback(
		native,
		[](GLFWwindow *, int c, const char **paths)
		{
			for (int i = 0; i < c; i++)
			{
				AddFile(paths[i]);
			}
		}
	);

	Ref<ImGuiLayer> imgui = ImGuiLayer::Create(native);
	imgui->Init();

	ImGui::SetCurrentContext(imgui->GetContext());

	auto api = RendererAPI::Create();
	Renderer renderer(std::move(api));

	while (!window->ShouldClose())
	{
		Window::PollEvents();

		if (window->IsMinimized())
			continue;

		renderer.BeginFrame();

		imgui->BeginFrame();

		Draw(*window);

		imgui->EndFrame(window->GetSize());

		renderer.EndFrame();

		window->Update();
	}

	imgui->Shutdown();
	RenderCommand::Shutdown();

	return 0;
}

void Draw(Window &window)
{
	static ImGuiWindowFlags window_flags;
	static std::unordered_set<int> selection;

	const ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->WorkPos);
	ImGui::SetNextWindowSize(viewport->WorkSize);
	ImGui::SetNextWindowViewport(viewport->ID);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	window_flags |= ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove;
	window_flags |= ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus;

	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

	if (ImGui::Begin("#MainSection", 0, window_flags))
	{
		if (ImGui::BeginMainMenuBar())
		{

			if (ImGui::MenuItem("Open"))
			{
				if (auto file = Platform::OpenFile(window, "(json)\0*.json\0(asset)\0*.asset"))
				{
					AddFile(file);
				}
			}

			if (ImGui::MenuItem("Open DLL"))
			{
				if (auto info = Platform::OpenFile(window, "(dll)\0*.dll\0"))
				{
					rttr::library lib(info.AsString());
					if (!lib.load())
					{
						LOG_ERROR("Failed to load dll");
					}
					else
					{
						sDlls.emplace_back(info.Path.filename().string());
					}
				}
			}
		}

		ImGui::EndMainMenuBar();

		auto size = ImGui::GetContentRegionAvail();
		if (ImGui::BeginTable("Loaded DLLs", 2, ImGuiTableFlags_BordersV | ImGuiTableFlags_SizingStretchSame, size))
		{

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			if (ImGui::BeginChild("Loaded Files"))
			{

				int i = 0;
				for (auto &s : sInputs)
				{
					ImGui::PushID(i);

					bool state = selection.contains(i);
					bool selected = ImGui::Selectable(s.Path.filename().string().c_str(), state);
					bool hovered = ImGui::IsItemHovered();

					if (selected)
					{
						if (!state)
						{
							selection.emplace(i);
						}
						else
						{
							selection.erase(i);
						}
					}

					if (hovered)
					{
						ImGui::SetTooltip(s.Path.string().c_str());
					}

					ImGui::PopID();

					i++;
				}
			}
			ImGui::EndChild();

			if (ImGui::BeginChild("Loaded Dlls"))
			{
				for (auto &s : sDlls)
				{
					ImGui::Text(s.c_str());
				}
			}
			ImGui::EndChild();

			ImGui::TableNextColumn();

			auto s = ImGui::GetContentRegionAvail();
			auto pos = ImGui::GetCursorPos() + s * .5f;
			auto buttonS = ImVec2{100, 50};
			ImGui::SetCursorPos(pos - buttonS * .5f);

			if (ImGui::Button("Convert", buttonS))
			{
				for (const auto &input : sInputs)
				{
					auto inputPath = input.SourceDirectory / input.Name;
					auto outputPath = input.SourceDirectory / input.Name;

					auto t = input.MetaData.Type;
					if (!t)
					{
						LOG_ERROR("No Valid Type was found in meta data");
						continue;
					}

					if (!t.get_constructor())
					{
						LOG_ERROR("No Default constructor was reflected for Type {} was found in meta data", t);
						continue;
					}

					auto asset = t.create().get_value<Ref<Asset>>();

					if (!asset)
						continue;

					if (input.JSON)
					{
						inputPath.replace_extension(".json");
						outputPath.replace_extension(".asset");

						if (AssetSerializer::ConvertToBinary(inputPath, outputPath, asset.get()))
							LOG_INFO("Converted to binary asset");
					}
					else
					{
						inputPath.replace_extension(".asset");
						outputPath.replace_extension(".json");

						if (AssetSerializer::ConvertToJSON(inputPath, outputPath, asset.get()))
							LOG_INFO("Converted binary asset to json");
					}
				}
			}
		}

		ImGui::EndTable();
	}

	ImGui::End();
	ImGui::PopStyleVar(3);

	if (ImGui::IsKeyPressed(ImGuiKey_Delete))
	{
		for (auto &i : selection)
			sInputs.erase(sInputs.begin() + i);

		selection.clear();
	}
}

void AddFile(const std::filesystem::path &fileName)
{
	FFileData info{};

	info.SourceDirectory = fileName.parent_path();
	info.Name = fileName.stem().string();
	info.JSON = fileName.extension() == ".json";
	info.Path = fileName;

	std::filesystem::path meta = info.SourceDirectory / (info.Name + ".meta");
	std::ifstream in(meta);
	if (in.fail())
	{
		LOG_ERROR("meta data not found at path {}", meta);
	}
	else
	{
		try
		{
			cereal::JSONInputArchive ar(in);
			ar(info.MetaData);
			LOG_INFO("loaded file  metadata");
		}
		catch (const std::exception &e)
		{
			LOG_ERROR(e.what());
		}
	}

	sInputs.emplace_back(info);
}