#include "asset/AssetSerializer.h"
#include "asset/AssetMetaData.h"
#include "core/Window.h"
#include "core/WindowInput.h"
#include "core/layers/ImGuiLayer.h"
#include "gfx/RenderCommand.h"
#include "core/platform/Platform.h"
#include <GLFW/glfw3.h>
#include "asset/FactoryRegistry.h"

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

	template <typename Ar>
	void Serialize(Ar &ar)
	{
		ar(SourceDirectory, Name, Path, MetaData, JSON);
	}
};

struct Settings
{
	std::filesystem::path OutputPath;
	std::vector<FFileData> Inputs;
	std::vector<std::filesystem::path> Plugins;

	template <typename Ar>
	void Serialize(Ar &ar)
	{
		ar(OutputPath, Inputs, Plugins);
		if (Ar::is_loading::value)
		{
			for (auto &s : Plugins)
			{
				rttr::library lib(s.string().c_str());
				if (!lib.load())
				{
					LOG_ERROR("Failed to load plugin");
				}
			}
		}
	}
};

Settings sSettings;

void SaveSettings()
{
	std::ofstream out("AssetConv.stg");
	cereal::BinaryOutputArchive ar(out);
	ar(sSettings);
}

void LoadSettings()
{
	std::ifstream in("AssetConv.stg");
	if (in.fail())
		return;

	cereal::BinaryInputArchive ar(in);
	ar(sSettings);
}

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

void CreateAsset(Ref<Asset> asset, const std::filesystem::path &path, const std::filesystem::path &outPath, bool external = true)
{
	if (!asset)
		return;

	auto importPath = path.is_absolute() ? path : std::filesystem::relative(path, outPath.parent_path());
	auto filename = path.stem().string();

	FAssetMetaData metadata{};
	metadata.Handle = UUID();
	metadata.Type = asset->get_type();
	metadata.Name = filename;
	metadata.SourcePath = external ? importPath : "";
	metadata.SourceTimeStamp = external ? std::filesystem::last_write_time(path).time_since_epoch().count() : 0;

	std::ofstream out(outPath / (filename + ".meta"), std::ios::out);
	if (!out)
		return;

	cereal::JSONOutputArchive ar(out);
	ar(MAKE_NVP("MetaData", metadata));

	AssetSerializer::Export(asset, outPath / (filename + ".asset"));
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

			if (ImGui::MenuItem("Load Plugin"))
			{
				if (auto info = Platform::OpenFile(window, "(dll)\0*.dll\0"))
				{
					rttr::library lib(info.AsString());
					if (!lib.load())
					{
						LOG_ERROR("Failed to load plugin");
					}
					else
					{
						sSettings.Plugins.emplace_back(info.Path);
					}
				}

				SaveSettings();
			}

			if (ImGui::BeginMenu("Import Menu"))
			{

				if (ImGui::MenuItem("Set Export Directory"))
				{

					if (auto info = Platform::GetDirectory(window))
					{
						sSettings.OutputPath = info;
						SaveSettings();
					}
				}

				if (ImGui::MenuItem("Import"))
				{

					if (auto info = Platform::OpenFile(window, "(All Files)\0*.*\0"))
					{
						auto ext = info.Path.extension().string();
						auto filename = info.Path.stem().string();

						auto factory = FactoryRegistry::Get().Find(ext);
						if (factory)
						{
							auto asset = factory->Import(info);

							CreateAsset(asset, info, sSettings.OutputPath);

							for (auto a : factory->GetOtherCreatedAssets())
							{

								auto type = a->get_type();

								auto name = filename + "_" + type.get_name();
								CreateAsset(a, name, sSettings.OutputPath, false);
							}
						}
					}
				}

				ImGui::EndMenu();
			}

			if (ImGui::MenuItem("Load Last Settings"))
			{
				LoadSettings();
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
					for (auto &s : sSettings.Inputs)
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
					for (auto &s : sSettings.Plugins)
					{
						ImGui::Text(s.stem().string().c_str());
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
					for (const auto &input : sSettings.Inputs)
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
				sSettings.Inputs.erase(sSettings.Inputs.begin() + i);

			selection.clear();
			SaveSettings();
		}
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

	sSettings.Inputs.emplace_back(info);
	SaveSettings();
}