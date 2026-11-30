#include "Lumen/ScriptRuntime.h"

#include <cmath>
#include <cstdlib>
#include <lauxlib.h>
#include <lua.h>
#include <lualib.h>
#include <map>
#include <stdexcept>

namespace Lumen
{

	namespace
	{
		struct ScriptContext
		{
			Scene* TargetScene = nullptr;
			const Project* TargetProject = nullptr;
			size_t AllocatedBytes = 0;
			int InstructionTicks = 1000;
		};

		void* Allocate(void* userData, void* pointer, size_t oldSize, size_t newSize)
		{
			auto& context = *static_cast<ScriptContext*>(userData);
			if (!pointer)
				oldSize = 0;
			if (newSize == 0)
			{
				context.AllocatedBytes -= oldSize;
				std::free(pointer);
				return nullptr;
			}
			constexpr size_t limit = 8 * 1024 * 1024;
			if (newSize > limit || context.AllocatedBytes - oldSize > limit - newSize)
				return nullptr;
			void* result = std::realloc(pointer, newSize);
			if (result)
				context.AllocatedBytes = context.AllocatedBytes - oldSize + newSize;
			return result;
		}

		ScriptContext& Context(lua_State* state)
		{
			void* userData = nullptr;
			lua_getallocf(state, &userData);
			return *static_cast<ScriptContext*>(userData);
		}

		void BudgetHook(lua_State* state, lua_Debug*)
		{
			if (--Context(state).InstructionTicks <= 0)
				luaL_error(state, "Script instruction budget exceeded");
		}

		std::string String(lua_State* state, int index)
		{
			if (lua_type(state, index) != LUA_TSTRING)
				throw std::invalid_argument("Expected string argument");
			size_t size = 0;
			const char* text = lua_tolstring(state, index, &size);
			return std::string(text, size);
		}

		EntityID ID(lua_State* state, int index)
		{
			if (!lua_isinteger(state, index) || lua_tointeger(state, index) <= 0)
				throw std::invalid_argument("Expected positive integer entity ID");
			return static_cast<EntityID>(lua_tointeger(state, index));
		}

		void PushJson(lua_State* state, const Json& value)
		{
			if (!lua_checkstack(state, 8))
				throw std::runtime_error("Lua stack limit reached");
			if (value.is_null())
				lua_pushnil(state);
			else if (value.is_boolean())
				lua_pushboolean(state, value.get<bool>());
			else if (value.is_number_integer())
				lua_pushinteger(state, value.get<lua_Integer>());
			else if (value.is_number())
				lua_pushnumber(state, value.get<double>());
			else if (value.is_string())
			{
				const auto& text = value.get_ref<const std::string&>();
				lua_pushlstring(state, text.data(), text.size());
			}
			else
			{
				lua_newtable(state);
				if (value.is_array())
				{
					lua_Integer index = 1;
					for (const auto& element : value)
					{
						PushJson(state, element);
						lua_rawseti(state, -2, index++);
					}
				}
				else
					for (auto entry = value.begin(); entry != value.end(); ++entry)
					{
						PushJson(state, entry.value());
						lua_setfield(state, -2, entry.key().c_str());
					}
			}
		}

		Json ReadJson(lua_State* state, int index, int depth = 0)
		{
			if (depth > 8 || !lua_checkstack(state, 8))
				throw std::invalid_argument("Component table too deeply nested");
			index = lua_absindex(state, index);
			switch (lua_type(state, index))
			{
			case LUA_TNIL:
				return nullptr;
			case LUA_TBOOLEAN:
				return lua_toboolean(state, index) != 0;
			case LUA_TNUMBER:
				if (lua_isinteger(state, index))
					return lua_tointeger(state, index);
				if (!std::isfinite(lua_tonumber(state, index)))
					throw std::invalid_argument("Nonfinite number");
				return lua_tonumber(state, index);
			case LUA_TSTRING:
				return String(state, index);
			case LUA_TTABLE:
				break;
			default:
				throw std::invalid_argument("Unsupported component value");
			}
			const size_t length = lua_rawlen(state, index);
			if (length > 64)
				throw std::length_error("Component array too large");
			Json result = length == 0 ? Json::object() : Json::array();
			size_t entries = 0;
			lua_pushnil(state);
			while (lua_next(state, index))
			{
				if (++entries > 64)
					throw std::length_error("Component table too large");
				if (length != 0)
				{
					if (!lua_isinteger(state, -2) || lua_tointeger(state, -2) < 1 ||
						static_cast<size_t>(lua_tointeger(state, -2)) > length)
						throw std::invalid_argument("Mixed or sparse component array");
				}
				else
					result[String(state, -2)] = ReadJson(state, -1, depth + 1);
				lua_pop(state, 1);
			}
			if (length != 0)
			{
				if (entries != length)
					throw std::invalid_argument("Sparse component array");
				for (size_t element = 1; element <= length; element++)
				{
					lua_rawgeti(state, index, static_cast<lua_Integer>(element));
					result.push_back(ReadJson(state, -1, depth + 1));
					lua_pop(state, 1);
				}
			}
			return result;
		}

		int Create(lua_State* state)
		{
			lua_pushinteger(state,
							static_cast<lua_Integer>(Context(state).TargetScene->CreateEntity(String(state, 1))));
			return 1;
		}
		int Destroy(lua_State* state)
		{
			lua_pushboolean(state, Context(state).TargetScene->DestroyEntity(ID(state, 1)));
			return 1;
		}
		int Exists(lua_State* state)
		{
			lua_pushboolean(state, Context(state).TargetScene->Exists(ID(state, 1)));
			return 1;
		}
		int Get(lua_State* state)
		{
			PushJson(state, GetComponent(Context(state).TargetScene->GetEntity(ID(state, 1)), String(state, 2)));
			return 1;
		}
		int Set(lua_State* state)
		{
			SetComponent(*Context(state).TargetScene, ID(state, 1), String(state, 2), ReadJson(state, 3));
			return 0;
		}
		int Spawn(lua_State* state)
		{
			auto& context = Context(state);
			lua_pushinteger(
				state, static_cast<lua_Integer>(context.TargetProject->Spawn(*context.TargetScene, String(state, 1))));
			return 1;
		}
		int Entities(lua_State* state)
		{
			PushJson(state, Context(state).TargetScene->GetEntityIDs());
			return 1;
		}

		template <int (*Function)(lua_State*)> int Guard(lua_State* state)
		{
			try
			{
				return Function(state);
			}
			catch (const std::exception& error)
			{
				lua_pushstring(state, error.what());
			}
			// Lua is compiled as C++; its internal non-std exceptions must reach lua_pcall.
			return lua_error(state);
		}

		void OpenLibraries(lua_State* state)
		{
			const luaL_Reg libraries[] = {{"_G", luaopen_base},	  {"table", luaopen_table}, {"string", luaopen_string},
										  {"math", luaopen_math}, {"utf8", luaopen_utf8},	{nullptr, nullptr}};
			for (const auto* library = libraries; library->name; library++)
			{
				luaL_requiref(state, library->name, library->func, 1);
				lua_pop(state, 1);
			}
			for (const auto* name : {"dofile", "loadfile", "load", "collectgarbage", "print", "pcall", "xpcall"})
			{
				lua_pushnil(state);
				lua_setglobal(state, name);
			}
			const luaL_Reg functions[] = {{"create", Guard<Create>},	 {"destroy", Guard<Destroy>},
										  {"exists", Guard<Exists>},	 {"get", Guard<Get>},
										  {"set", Guard<Set>},			 {"spawn", Guard<Spawn>},
										  {"entities", Guard<Entities>}, {nullptr, nullptr}};
			lua_newtable(state);
			luaL_setfuncs(state, functions, 0);
			lua_setglobal(state, "engine");
		}

		struct Instance
		{
			ScriptContext Context;
			std::unique_ptr<lua_State, decltype(&lua_close)> State {nullptr, lua_close};
			std::string Asset;
			bool Started = false;

			void Check(int status)
			{
				if (status == LUA_OK)
					return;
				const char* message =
					lua_type(State.get(), -1) == LUA_TSTRING ? lua_tostring(State.get(), -1) : nullptr;
				const std::string error = message ? message : "Unknown Lua failure";
				lua_settop(State.get(), 0);
				throw std::runtime_error(Asset + ": " + error);
			}

			void Call(const char* name, EntityID id, double delta = -1.0)
			{
				auto* state = State.get();
				if (!lua_checkstack(state, 4))
					throw std::runtime_error("Cannot reserve callback stack");
				struct CallData
				{
					const char* Name;
					EntityID ID;
					double Delta;
				};
				CallData call {name, id, delta};
				lua_pushcfunction(state,
								  [](lua_State* callbackState) -> int
								  {
									  const auto& data = *static_cast<CallData*>(lua_touserdata(callbackState, 1));
									  lua_pushglobaltable(callbackState);
									  lua_pushstring(callbackState, data.Name);
									  lua_rawget(callbackState, -2);
									  lua_remove(callbackState, -2);
									  if (lua_isnil(callbackState, -1))
										  return 0;
									  if (!lua_isfunction(callbackState, -1))
										  return luaL_error(callbackState, "%s must be a function", data.Name);
									  lua_pushinteger(callbackState, static_cast<lua_Integer>(data.ID));
									  if (data.Delta >= 0.0)
										  lua_pushnumber(callbackState, data.Delta);
									  lua_call(callbackState, data.Delta >= 0.0 ? 2 : 1, 0);
									  return 0;
								  });
				lua_pushlightuserdata(state, &call);
				Context.InstructionTicks = 1000;
				try
				{
					Check(lua_pcall(state, 1, 0, 0));
				}
				catch (const std::exception& error)
				{
					throw std::runtime_error("Entity " + std::to_string(id) + ": " + error.what());
				}
			}
		};
	} // namespace

	struct ScriptRuntime::Impl
	{
		Scene& TargetScene;
		const Project& TargetProject;
		std::map<EntityID, std::unique_ptr<Instance>> Instances;
		bool Failed = false;
		bool Stopped = false;

		void Remove(EntityID id)
		{
			auto node = Instances.extract(id);
			if (!node.empty() && node.mapped()->Started)
				node.mapped()->Call("OnDestroy", id);
		}

		void Update(double delta)
		{
			const auto snapshot = TargetScene.GetEntityIDs();
			std::vector<EntityID> oldIDs;
			for (const auto& [id, instance] : Instances)
			{
				(void)instance;
				oldIDs.push_back(id);
			}
			for (const auto id : oldIDs)
			{
				if (!TargetScene.Exists(id) || !TargetScene.GetEntity(id).Script ||
					TargetScene.GetEntity(id).Script->Asset != Instances.at(id)->Asset)
					Remove(id);
			}
			for (const auto id : snapshot)
			{
				if (!TargetScene.Exists(id) || !TargetScene.GetEntity(id).Script)
					continue;
				const std::string asset = TargetScene.GetEntity(id).Script->Asset;
				if (Instances.contains(id) && Instances.at(id)->Asset != asset)
					Remove(id);
				if (!TargetScene.Exists(id) || !TargetScene.GetEntity(id).Script)
					continue;
				if (!Instances.contains(id))
				{
					auto instance = std::make_unique<Instance>();
					instance->Context.TargetScene = &TargetScene;
					instance->Context.TargetProject = &TargetProject;
					instance->Asset = TargetScene.GetEntity(id).Script->Asset;
					instance->State.reset(lua_newstate(Allocate, &instance->Context));
					if (!instance->State)
						throw std::runtime_error("Cannot create Lua state");
					OpenLibraries(instance->State.get());
					lua_sethook(instance->State.get(), BudgetHook, LUA_MASKCOUNT, 1000);
					const auto source = TargetProject.ReadText(instance->Asset);
					instance->Check(luaL_loadbufferx(instance->State.get(), source.data(), source.size(),
													 instance->Asset.c_str(), "t"));
					instance->Check(lua_pcall(instance->State.get(), 0, 0, 0));
					if (!TargetScene.Exists(id) || !TargetScene.GetEntity(id).Script ||
						TargetScene.GetEntity(id).Script->Asset != instance->Asset)
						continue;
					Instances.emplace(id, std::move(instance));
					Instances.at(id)->Started = true;
					Instances.at(id)->Call("OnCreate", id);
				}
				if (TargetScene.Exists(id) && TargetScene.GetEntity(id).Script &&
					TargetScene.GetEntity(id).Script->Asset == Instances.at(id)->Asset)
					Instances.at(id)->Call("OnUpdate", id, delta);
			}
		}
	};

	ScriptRuntime::ScriptRuntime(Scene& scene, const Project& project)
		: m_Impl(std::make_unique<Impl>(Impl {scene, project, {}, false, false}))
	{
	}
	ScriptRuntime::~ScriptRuntime() = default;

	void ScriptRuntime::Update(double deltaSeconds)
	{
		if (!std::isfinite(deltaSeconds) || deltaSeconds <= 0.0 || deltaSeconds > 1.0)
			throw std::invalid_argument("Script timestep must be in (0, 1]");
		if (m_Impl->Failed || m_Impl->Stopped)
			throw std::logic_error("Script runtime is stopped or faulted");
		try
		{
			m_Impl->Update(deltaSeconds);
		}
		catch (...)
		{
			m_Impl->Failed = true;
			throw;
		}
	}

	void ScriptRuntime::Stop()
	{
		if (m_Impl->Stopped)
			return;
		m_Impl->Stopped = true;
		std::exception_ptr failure;
		while (!m_Impl->Instances.empty())
		{
			try
			{
				m_Impl->Remove(m_Impl->Instances.begin()->first);
			}
			catch (...)
			{
				if (!failure)
					failure = std::current_exception();
			}
		}
		if (failure)
			std::rethrow_exception(failure);
	}

} // namespace Lumen
