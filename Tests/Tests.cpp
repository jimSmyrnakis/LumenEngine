#include "Lumen/CommandProcessor.h"
#include "Lumen/FixedStep.h"

#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <set>

namespace
{

	using Test = std::pair<std::string, std::function<void()>>;
	std::vector<Test> s_Tests;
	std::filesystem::path s_Root;

	void Check(bool condition, const char* expression, int line)
	{
		if (!condition)
			throw std::runtime_error(std::string(expression) + " at line " + std::to_string(line));
	}

#define CHECK(expression) Check(static_cast<bool>(expression), #expression, __LINE__)

	template <typename Function> void Throws(Function&& function)
	{
		bool threw = false;
		try
		{
			function();
		}
		catch (const std::exception&)
		{
			threw = true;
		}
		CHECK(threw);
	}

	void Write(const std::string& name, const std::string& source)
	{
		std::ofstream output(s_Root / name, std::ios::binary);
		output << source;
		if (!output)
			throw std::runtime_error("Test fixture write failed");
	}

	Lumen::EntityID Scripted(Lumen::Scene& scene, const std::string& path)
	{
		Lumen::EntityData data;
		data.Name = path;
		data.Script = Lumen::ScriptComponent {path};
		return scene.Instantiate(data);
	}

	void Add(const std::string& name, std::function<void()> test)
	{
		s_Tests.emplace_back(name, std::move(test));
	}

	void RegisterTests()
	{
		Add("entity creation, destruction, and monotonic IDs",
			[]
			{
				Lumen::Scene scene;
				const auto first = scene.CreateEntity("First");
				CHECK(scene.Exists(first));
				CHECK(scene.DestroyEntity(first));
				CHECK(!scene.DestroyEntity(first));
				CHECK(scene.CreateEntity("Second") > first);
				Throws([&] { (void)scene.GetEntity(first); });
			});
		Add("failed creation does not consume an ID",
			[]
			{
				Lumen::Scene scene;
				Throws([&] { scene.CreateEntity(""); });
				CHECK(scene.CreateEntity("Valid") == 1);
			});
		Add("ID exhaustion never wraps",
			[]
			{
				Lumen::Scene scene;
				scene.SetNextID(Lumen::MaxEntityID);
				Throws([&] { scene.CreateEntity("Exhausted"); });
				CHECK(scene.GetEntityCount() == 0);
			});
		Add("deleted IDs remain retired across serialization",
			[]
			{
				Lumen::Scene scene;
				scene.DestroyEntity(scene.CreateEntity("Gone"));
				auto restored = Lumen::DeserializeScene(Lumen::SerializeScene(scene));
				CHECK(restored.CreateEntity("New") == 2);
			});
		Add("invalid entity replacement is transactional",
			[]
			{
				Lumen::Scene scene;
				const auto id = scene.CreateEntity("Original");
				auto data = scene.GetEntity(id);
				data.Transform.Scale.x = 0.0f;
				Throws([&] { scene.ReplaceEntity(id, data); });
				CHECK(scene.GetEntity(id).Transform.Scale.x == 1.0f);
			});
		Add("randomized lifecycle preserves live IDs",
			[]
			{
				std::mt19937 random(42);
				Lumen::Scene scene;
				std::set<Lumen::EntityID> live;
				for (int step = 0; step < 1000; step++)
				{
					if (live.empty() || random() % 2 == 0)
						live.insert(scene.CreateEntity("Entity"));
					else
					{
						scene.DestroyEntity(*live.begin());
						live.erase(live.begin());
					}
					const auto ids = scene.GetEntityIDs();
					CHECK(std::set<Lumen::EntityID>(ids.begin(), ids.end()) == live);
				}
			});
		Add("all components round trip",
			[]
			{
				Lumen::Project project(std::filesystem::path(LUMEN_SOURCE_DIR) / "Assets/FeatureLab");
				const auto scene = project.LoadScene("Scene.json");
				const auto document = Lumen::SerializeScene(scene);
				CHECK(Lumen::SerializeScene(Lumen::DeserializeScene(document)) == document);
			});
		Add("component registry matches feature coverage manifest",
			[]
			{
				Lumen::Project project(std::filesystem::path(LUMEN_SOURCE_DIR) / "Assets/FeatureLab");
				const auto manifest = project.ReadJson("Coverage.json");
				CHECK(manifest.at("Components") == Lumen::Json(Lumen::ComponentNames));
				CHECK(manifest.at("ScriptFunctions") == Lumen::Json(Lumen::ScriptFunctions));
				const auto scene = project.LoadScene("Scene.json");
				for (const auto name : Lumen::ComponentNames)
					CHECK(!Lumen::GetComponent(scene.GetEntity(1), std::string(name)).is_null());
			});
		Add("unknown and duplicate JSON keys rejected",
			[]
			{
				Throws([] { (void)Lumen::ParseJson("{\"x\":1,\"x\":2}"); });
				Lumen::Scene scene;
				auto document = Lumen::SerializeScene(scene);
				document["Unexpected"] = true;
				Throws([&] { (void)Lumen::DeserializeScene(document); });
			});
		Add("JSON nesting is bounded",
			[] { Throws([] { (void)Lumen::ParseJson(std::string(70, '[') + "0" + std::string(70, ']')); }); });
		Add("invalid scene version rejected",
			[]
			{
				auto document = Lumen::SerializeScene(Lumen::Scene {});
				for (const Lumen::Json& value : {Lumen::Json(2), Lumen::Json(1.0), Lumen::Json(true)})
				{
					document["Version"] = value;
					Throws([&] { (void)Lumen::DeserializeScene(document); });
				}
			});
		Add("duplicate entity IDs rejected",
			[]
			{
				Lumen::Scene scene;
				scene.CreateEntity("Entity");
				auto document = Lumen::SerializeScene(scene);
				document["Entities"].push_back(document["Entities"][0]);
				Throws([&] { (void)Lumen::DeserializeScene(document); });
			});
		Add("invalid persisted ID and next-ID values rejected",
			[]
			{
				for (const Lumen::Json& value : {Lumen::Json(-1), Lumen::Json(0), Lumen::Json(1.5), Lumen::Json(true),
												 Lumen::Json("1"), Lumen::Json(UINT64_MAX)})
					Throws([&] { (void)Lumen::ReadEntityID(value); });
				Lumen::Scene scene;
				scene.CreateEntity("Entity");
				auto document = Lumen::SerializeScene(scene);
				document["NextID"] = 1;
				Throws([&] { (void)Lumen::DeserializeScene(document); });
			});
		Add("required transform cannot be removed",
			[]
			{
				Lumen::Scene scene;
				const auto id = scene.CreateEntity("Entity");
				Throws([&] { Lumen::SetComponent(scene, id, "Transform", nullptr); });
				Throws([&] { Lumen::SetComponent(scene, id, "Unknown", nullptr); });
			});
		Add("optional component can be added and removed",
			[]
			{
				Lumen::Scene scene;
				const auto id = scene.CreateEntity("Entity");
				Lumen::SetComponent(scene, id, "Light", {{"Color", {1, 1, 1}}, {"Intensity", 2}});
				CHECK(scene.GetEntity(id).Light->Intensity == 2.0f);
				Lumen::SetComponent(scene, id, "Light", nullptr);
				CHECK(!scene.GetEntity(id).Light);
			});
		for (const auto value :
			 {-1.0f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()})
		{
			Add("reject invalid material scalar " + std::to_string(value),
				[value]
				{
					Lumen::EntityData data;
					data.Name = "Invalid";
					data.Mesh = Lumen::MeshComponent {"mesh.gltf", glm::vec3(1.0f), value, 0.5f};
					Throws([&] { Lumen::Scene::Validate(data); });
				});
		}
		Add("component boundary validation",
			[]
			{
				Lumen::EntityData data;
				data.Name = "Bounds";
				data.Camera = Lumen::CameraComponent {};
				data.Camera->FarClip = data.Camera->NearClip;
				Throws([&] { Lumen::Scene::Validate(data); });
				data.Camera.reset();
				data.RigidBody = Lumen::RigidBodyComponent {};
				data.RigidBody->Mass = 0;
				Throws([&] { Lumen::Scene::Validate(data); });
				data.RigidBody.reset();
				data.Audio = Lumen::AudioComponent {"test.wav", 17.0f, false};
				Throws([&] { Lumen::Scene::Validate(data); });
			});
		for (const std::string path :
			 {"../escape", "/absolute", "C:/Windows", "folder/../escape", "folder\\file", "./file", ""})
			Add("reject asset path " + path, [path] { Throws([&] { Lumen::Project::ValidateAssetPath(path); }); });
		Add("atomic save overwrites and loads",
			[]
			{
				Lumen::Project project(s_Root);
				Lumen::Scene scene;
				scene.CreateEntity("One");
				project.SaveScene("Saved.json", scene);
				scene.CreateEntity("Two");
				project.SaveScene("Saved.json", scene);
				CHECK(project.LoadScene("Saved.json").GetEntityCount() == 2);
				CHECK(!std::filesystem::exists(s_Root / "Saved.json.tmp"));
				CHECK(!std::filesystem::exists(s_Root / "Saved.json.lock"));
			});
		Add("save preserves existing temporary file and original",
			[]
			{
				Lumen::Project project(s_Root);
				project.SaveScene("Locked.json", Lumen::Scene {});
				Write("Locked.json.tmp", "recover me");
				Throws([&] { project.SaveScene("Locked.json", Lumen::Scene {}); });
				CHECK(project.ReadText("Locked.json.tmp") == "recover me");
				CHECK(project.LoadScene("Locked.json").GetEntityCount() == 0);
			});
		Add("missing project and assets are errors",
			[]
			{
				Throws([] { Lumen::Project missing(s_Root / "missing"); });
				Lumen::Project project(s_Root);
				Lumen::Scene scene;
				Scripted(scene, "missing.lua");
				Throws([&] { project.ValidateAssets(scene); });
			});
		Add("fixed step fractional accumulation",
			[]
			{
				Lumen::FixedStep step(0.01, 4);
				CHECK(step.Advance(0.005).Steps == 0);
				CHECK(step.Advance(0.005).Steps == 1);
				CHECK(step.Advance(0.0).Alpha == 0.0);
			});
		Add("fixed step catchup bounded and dropped time reported",
			[]
			{
				Lumen::FixedStep step(0.01, 4);
				const auto result = step.Advance(1.0);
				CHECK(result.Steps == 4);
				CHECK(result.Alpha >= 0 && result.Alpha < 1);
				CHECK(std::abs(result.DroppedSeconds - 0.96) < 0.00001);
			});
		Add("fixed step rejects invalid inputs",
			[]
			{
				Throws([] { Lumen::FixedStep step(0.0); });
				Throws([] { Lumen::FixedStep step(0.01, 0); });
				Lumen::FixedStep step;
				Throws([&] { step.Advance(-1); });
				Throws([&] { step.Advance(std::numeric_limits<double>::quiet_NaN()); });
			});
		Add("Lua top-level destruction prevents callback creation",
			[]
			{
				Write("TopLevel.lua", "engine.destroy(1); function OnCreate() error('must not create') end");
				Lumen::Scene scene;
				Scripted(scene, "TopLevel.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				CHECK(scene.GetEntityCount() == 0);
			});
		Add("Lua global metatable cannot intercept callback lookup",
			[]
			{
				Write("GlobalMeta.lua", "setmetatable(_G, {__index=function() error('intercepted') end})");
				Lumen::Scene scene;
				Scripted(scene, "GlobalMeta.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				scripts.Stop();
			});
		Add("portable paths reject device names and malformed separators",
			[]
			{
				for (const auto* path : {"NUL.txt", "folder/COM1", "prn", "asset.", "asset ", "a//b", "a?b", "a/"})
					Throws([&] { Lumen::Project::ValidateAssetPath(path); });
			});
		Add("boolean values cannot become numeric component fields",
			[]
			{
				Lumen::Scene scene;
				const auto id = scene.CreateEntity("Typed");
				auto transform = Lumen::GetComponent(scene.GetEntity(id), "Transform");
				transform["Translation"][0] = true;
				Throws([&] { Lumen::SetComponent(scene, id, "Transform", transform); });
			});
		Add("oversized saves preserve the previous file",
			[]
			{
				Lumen::Project project(s_Root);
				project.WriteJson("SizeLimit.json", {{"kept", true}});
				Throws([&] { project.WriteJson("SizeLimit.json", std::string(16 * 1024 * 1024, 'x')); });
				CHECK(project.ReadJson("SizeLimit.json").at("kept") == true);
				CHECK(!std::filesystem::exists(s_Root / "SizeLimit.json.lock"));
			});
		Add("Lua VM state is isolated per entity",
			[]
			{
				Write("Isolation.lua",
					  "counter=0; function OnUpdate(id,dt) counter=counter+1; local t=engine.get(id,'Transform'); "
					  "t.Translation[1]=counter; engine.set(id,'Transform',t) end");
				Lumen::Scene scene;
				const auto a = Scripted(scene, "Isolation.lua");
				const auto b = Scripted(scene, "Isolation.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				scripts.Update(0.1);
				CHECK(scene.GetEntity(a).Transform.Translation.x == 2.0f);
				CHECK(scene.GetEntity(b).Transform.Translation.x == 2.0f);
				scripts.Stop();
			});
		Add("Lua destroy during creation skips update",
			[]
			{
				Write("SelfDestroy.lua",
					  "function OnCreate(id) engine.destroy(id) end; function OnUpdate() error('must not update') end");
				Lumen::Scene scene;
				Scripted(scene, "SelfDestroy.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				scripts.Update(0.1);
				CHECK(scene.GetEntityCount() == 0);
			});
		Add("Lua destruction of a later entity skips its creation",
			[]
			{
				Write("Killer.lua", "function OnUpdate() engine.destroy(2) end");
				Write("Victim.lua", "function OnCreate() error('must not create') end");
				Lumen::Scene scene;
				Scripted(scene, "Killer.lua");
				Scripted(scene, "Victim.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				CHECK(scene.GetEntityCount() == 1);
			});
		Add("Lua newly spawned scripts wait for next update",
			[]
			{
				Write("Child.lua", "function OnCreate(id) local t=engine.get(id,'Transform'); t.Translation[1]=10; "
								   "engine.set(id,'Transform',t) end");
				Write("Parent.lua", "function OnCreate() local id=engine.create('child'); "
									"engine.set(id,'Script',{Asset='Child.lua'}) end");
				Lumen::Scene scene;
				Scripted(scene, "Parent.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				CHECK(scene.GetEntity(2).Transform.Translation.x == 0.0f);
				scripts.Update(0.1);
				CHECK(scene.GetEntity(2).Transform.Translation.x == 10.0f);
			});
		Add("Lua destroy callback runs once on stop",
			[]
			{
				Write("Stop.lua", "function OnDestroy() engine.create('cleanup') end");
				Lumen::Scene scene;
				Scripted(scene, "Stop.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				scripts.Stop();
				scripts.Stop();
				CHECK(scene.GetEntityCount() == 2);
				Throws([&] { scripts.Update(0.1); });
			});
		Add("Lua removed scripts receive destroy",
			[]
			{
				Write("Remove.lua", "function OnDestroy() engine.create('cleanup') end");
				Lumen::Scene scene;
				const auto id = Scripted(scene, "Remove.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
				Lumen::SetComponent(scene, id, "Script", nullptr);
				scripts.Update(0.1);
				CHECK(scene.GetEntityCount() == 2);
			});
		for (const auto& [name, source] : std::vector<std::pair<std::string, std::string>> {
				 {"Syntax", "function broken("},
				 {"InstructionBudget", "function OnUpdate() while true do end end"},
				 {"MemoryBudget", "function OnUpdate() local s=string.rep('a',20000000) end"},
				 {"StaleID", "function OnUpdate() engine.get(999,'Transform') end"},
				 {"BadID", "function OnUpdate() engine.destroy(1.5) end"},
				 {"BadArgument", "function OnUpdate() engine.create({}) end"},
				 {"Cycle", "function OnUpdate(id) local t={}; t.self=t; engine.set(id,'Transform',t) end"},
				 {"MixedArray", "function OnUpdate(id) local t=engine.get(id,'Transform'); t.Scale.extra=1; "
								"engine.set(id,'Transform',t) end"},
				 {"BadCallback", "OnUpdate = 42"},
				 {"Traversal", "function OnUpdate() engine.spawn('../secret.json') end"}})
		{
			Add("Lua error isolation: " + name,
				[name, source]
				{
					Write(name + ".lua", source);
					Lumen::Scene scene;
					Scripted(scene, name + ".lua");
					Lumen::Project project(s_Root);
					Lumen::ScriptRuntime scripts(scene, project);
					Throws([&] { scripts.Update(0.1); });
					Throws([&] { scripts.Update(0.1); });
				});
		}
		Add("Lua restricted standard libraries",
			[]
			{
				Write("Libraries.lua",
					  "assert(io==nil and os==nil and debug==nil and package==nil and require==nil and load==nil and "
					  "pcall==nil and coroutine==nil); assert(math and table and string and utf8)");
				Lumen::Scene scene;
				Scripted(scene, "Libraries.lua");
				Lumen::Project project(s_Root);
				Lumen::ScriptRuntime scripts(scene, project);
				scripts.Update(0.1);
			});
		Add("editor load failures preserve working scene",
			[]
			{
				Write("Invalid.json", "{}");
				Lumen::CommandProcessor commands(s_Root);
				commands.Execute({{"command", "create"}, {"name", "Kept"}});
				Throws([&] { commands.Execute({{"command", "load"}, {"path", "Invalid.json"}}); });
				CHECK(commands.GetScene().GetEntityCount() == 1);
			});
		Add("editor rejects malformed commands and preserves state",
			[]
			{
				Lumen::CommandProcessor commands(s_Root);
				Throws([&] { commands.Execute({{"command", "create"}, {"name", "x"}, {"typo", true}}); });
				Throws([&] { commands.Execute({{"command", "unknown"}}); });
				CHECK(commands.GetScene().GetEntityCount() == 0);
			});
		Add("editor simulation leaves authored scene unchanged",
			[]
			{
				Lumen::CommandProcessor commands(std::filesystem::path(LUMEN_SOURCE_DIR) / "Assets/FeatureLab");
				commands.Execute({{"command", "load"}, {"path", "Scene.json"}});
				const auto before = Lumen::SerializeScene(commands.GetScene());
				const auto result = commands.Execute({{"command", "simulate"}, {"frames", 10}, {"dt", 0.1}});
				CHECK(before == Lumen::SerializeScene(commands.GetScene()));
				CHECK(result != before);
			});
	}
} // namespace

int main()
{
	try
	{
		s_Root = std::filesystem::current_path() / ("UnitAssets-" + std::to_string(std::random_device {}()));
		if (!std::filesystem::create_directory(s_Root))
			throw std::runtime_error("Test directory collision");
		RegisterTests();
		size_t failed = 0;
		for (const auto& [name, test] : s_Tests)
		{
			try
			{
				test();
				std::cout << "PASS " << name << '\n';
			}
			catch (const std::exception& error)
			{
				failed++;
				std::cerr << "FAIL " << name << ": " << error.what() << '\n';
			}
		}
		std::cout << s_Tests.size() - failed << '/' << s_Tests.size() << " tests passed\n";
		std::filesystem::remove_all(s_Root);
		return failed == 0 ? 0 : 1;
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}
}
