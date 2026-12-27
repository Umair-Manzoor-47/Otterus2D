#include "ScriptingSystem.h"
#include "Identification.h"
#include "../ECS/Components/ScriptComponent.h"
#include "../ECS/Components/TransformComponent.h"
#include "../ECS/Components/SpriteComponent.h"
#include "../ECS/Components/AnimationComponent.h"
#include "../ECS/Components/BoxColliderComponent.h"
#include "../ECS/Components/CircleColliderComponent.h"
#include "../ECS/Components/PhysicsComponent.h"
#include "../ECS/Components/TextComponent.h"
#include "../ECS/Components/RigidBodyComponent.h"

#include "../ECS/Entity.h"
#include <logger/Logger.h>
#include <fmt/format.h>
#include "../Scripting/GlmLuaBindings.h"
#include "../Scripting/InputManager.h"
#include "../Resources/AssetManager.h"
#include "../Scripting/SoundBindings.h"
#include "../Scripting/RendererBindings.h"
#include "../Scripting/UserDataBindings.h"
#include "../Scripting/ContactListenerBind.h"

#include "../States/StateStack.h"
#include "../States/State.h"
#include "../States/StateMachine.h"

#include <OtterusUtilities/Timer.h>
#include <OtterusUtilities/RandomGenerator.h>

#include "Core/ECS/Components/LightComponent.h"
#include "../CoreUtilities/CoreEngineData.h"
#include "../CoreUtilities/FollowCamera.h"
#include "Core/ECS/MainRegistry.h"


using namespace otterus_core::ECS;
using namespace otterus_resources;

namespace otterus_core::Systems {
	ScriptingSystem::ScriptingSystem()
		: m_mainLoaded{false}
	{}
	bool ScriptingSystem::LoadMainScript(sol::state& lua, Registry& registry, const std::string& scriptPath)
	{
		m_mainLoaded = false;

		try {
		
			auto result = lua.safe_script_file(scriptPath);
		}
		catch (sol::error& err)
		{
			OTTERUS_ERROR("Failed to load main lua script at [{0}], Error: {1}", scriptPath, err.what());
			return false;
		}

		sol::table main_lua = lua["main"];
		sol::optional<sol::table> updateExists = main_lua[1];

		if (updateExists == sol::nullopt)
		{
			OTTERUS_ERROR("There is no update function in main.lua.");
			return false;
		}

		sol::table update_script = main_lua[1];
		sol::function update = update_script["update"];


		sol::optional<sol::table> renderExists = main_lua[2];

		if (renderExists == sol::nullopt)
		{
			OTTERUS_ERROR("There is no render function in main.lua.");
			return false;
		}

		sol::table render_script = main_lua[2];
		sol::function render = render_script["render"];

		Entity mainLuaScript{registry, "main_script", ""};
		mainLuaScript.AddComponent<ScriptComponent>(
			ScriptComponent{
			.update = update,
			.render = render
			}
		);

		m_mainLoaded = true;

		return true;
	}
	void ScriptingSystem::Update(Registry& registry)
	{
		if (!m_mainLoaded) {
			OTTERUS_ERROR("Main script has not been loaded.");
			return;
		}

		auto view = registry.GetRegistry().view<ScriptComponent>();

		for (const auto& entity : view) {
		
			Entity ent{ registry, entity };
			if (ent.GetName() != "main_script") continue;

			auto& script = ent.GetComponent<ScriptComponent>();
			auto err = script.update(entity);
			if (!err.valid()) {
				sol::error error = err;
				OTTERUS_ERROR("Error Running the update script: {0}", error.what());
				
			}
		
		}

		auto lua = registry.GetContext<std::shared_ptr<sol::state>>();
		if (lua) lua->collect_garbage();
	
	}
	void ScriptingSystem::Render(Registry& registry)
	{
		if (!m_mainLoaded) {
			OTTERUS_ERROR("Main script has not been loaded.");
			return;
		}
		auto view = registry.GetRegistry().view<ScriptComponent>();

		for (const auto& entity : view) {

			Entity ent{ registry, entity };
			if (ent.GetName() != "main_script") continue;

			auto& script = ent.GetComponent<ScriptComponent>();
			auto err = script.render(entity);
			if (!err.valid()) {
				sol::error error = err;
				OTTERUS_ERROR("Error Running the render script: {0}", error.what());

			}

		}

		auto lua = registry.GetContext<std::shared_ptr<sol::state>>();
		if (lua) lua->collect_garbage();
	}

	auto create_timer = [](sol::state& lua) {
		using namespace otterus_utils;
		lua.new_usertype<Timer>(
			"Timer",
			sol::call_constructor,
			sol::constructors<Timer()>(),
			"start", &Timer::Start,
			"stop", &Timer::Stop,
			"pause", &Timer::Pause,
			"resume", &Timer::Resume,
			"is_running", &Timer::IsRunning,
			"is_paused", &Timer::IsPaused,
			"elapsed_ms", &Timer::ElapsedMS,
			"elapsed_sec", &Timer::ElapsedSec,
			"restart", [](Timer& timer) {
				if (timer.IsRunning())
					timer.Stop();

				timer.Start();
			}
		
		);

		
	};

	auto create_lua_logger = [](sol::state& lua) {
		auto log_handler = [](sol::this_state s, otterus_logger::LogType type, sol::variadic_args va) {
			if (va.size() == 0) return;

			sol::state_view L = s;
			std::string message;

			if (va.size() == 1) {
				sol::object obj = va[0];
				sol::protected_function to_str = L["tostring"];
				auto res = to_str(obj);
				if (res.valid()) {
					message = res.get<std::string>();
				} else {
					message = "<unprintable object>";
				}
			} else if (va[0].is<std::string>()) {
				sol::protected_function str_format = L["string"]["format"];
				auto result = str_format(va);
				if (result.valid()) {
					message = result.get<std::string>();
				} else {
					for (auto it = va.begin(); it != va.end(); ++it) {
						if (!message.empty()) message += "\t";
						sol::object obj = *it;
						sol::protected_function to_str = L["tostring"];
						auto res = to_str(obj);
						if (res.valid()) message += res.get<std::string>();
					}
				}
			} else {
				for (auto it = va.begin(); it != va.end(); ++it) {
					if (!message.empty()) message += "\t";
					sol::object obj = *it;
					sol::protected_function to_str = L["tostring"];
					auto res = to_str(obj);
					if (res.valid()) message += res.get<std::string>();
				}
			}

			lua_State* l_state = s;
			std::string origin = "Lua Script";
			lua_Debug ar;
			if (lua_getstack(l_state, 1, &ar) && lua_getinfo(l_state, "nSl",
				&ar)) {
				std::string_view src = ar.short_src;
				origin = (ar.name && ar.name[0] != '\0')
					? fmt::format("{0}:{1} in {2}()", src, ar.currentline, ar.name)
					: fmt::format("{0}:{1}", src, ar.currentline);
			}

			auto& logger = otterus_logger::Logger::GetInstance();
			switch (type) {
				case otterus_logger::LogType::INFO:
					logger.LuaLog(message, origin);
					break;
				case otterus_logger::LogType::WARN:
					logger.LuaWarn(message, origin);
					break;
				case otterus_logger::LogType::ERR:
					logger.LuaError(message, origin);
					break;
				default:
					break;
			}
		};

		auto ot_log_fn = [log_handler](sol::this_state s, sol::variadic_args va) {
			log_handler(s, otterus_logger::LogType::INFO, va);
		};
		auto ot_warn_fn = [log_handler](sol::this_state s, sol::variadic_args va) {
			log_handler(s, otterus_logger::LogType::WARN, va);
		};
		auto ot_error_fn = [log_handler](sol::this_state s, sol::variadic_args va) {
			log_handler(s, otterus_logger::LogType::ERR, va);
		};

		// Direct C++ global functions
		lua.set_function("OT_log", ot_log_fn);
		lua.set_function("OT_warn", ot_warn_fn);
		lua.set_function("OT_error", ot_error_fn);

		lua.set_function("OTWarn", ot_warn_fn);
		lua.set_function("OTError", ot_error_fn);

		// OTLog table with __call: supports OTLog("...") and OTLog.log / warn / error
		sol::table otLog = lua.create_named_table("OTLog");
		otLog["log"] = ot_log_fn;
		otLog["warn"] = ot_warn_fn;
		otLog["error"] = ot_error_fn;

		sol::table otLogMeta = lua.create_table();
		otLogMeta[sol::meta_function::call] = [ot_log_fn](sol::table, sol::this_state s, sol::variadic_args va) {
			ot_log_fn(s, va);
		};
		otLog[sol::metatable_key] = otLogMeta;

		// Backward-compatible Logger table: Logger.log, Logger.warn, Logger.error
		sol::table loggerTable = lua.create_named_table("Logger");
		loggerTable["log"] = ot_log_fn;
		loggerTable["warn"] = ot_warn_fn;
		loggerTable["error"] = ot_error_fn;

		// Idiomatic Lua assert hook with error logging and original return values
		lua.safe_script(R"(
				local orig_assert = assert
				assert = function(cond, message, ...)
					if not cond then 
						if select("#", ...) == 0 then
							OT_error(tostring(message or "assertion failed!"))
						else
							OT_error(string.format(message, ...))
						end
					end 
					return orig_assert(cond, message)
				end
			)");
	};

	void ScriptingSystem::RegisterLuaBindings(sol::state& lua, Registry& registry)
	{
		Scripting::GLMBindings::CreateGLMBindings(lua);
		InputManager::CreateLuaBindings(lua, registry);
		AssetManager::CreateLuaAssetManager(lua);
		Scripting::SoundBinder::CreateSoundBind(lua);
		Scripting::RendererBinder::CreateRendererBind(lua, registry);
		Scripting::UserDataBinder::CreateLuaUserData(lua);
		Scripting::ContactListenerBinder::CreateLuaContactListener(lua, registry.GetRegistry());
		State::CreateLuaStateBind(lua);
		StateStack::CreateLuaStateStackBind(lua);
		StateMachine::CreateLuaStateMachine(lua);
		FollowCamera::CreateLuaFollowCamera(lua, registry);

		create_timer(lua);
		create_lua_logger(lua);

		Registry::CreateLuaRegistryBind(lua, registry);
		Entity::CreateLuaEntityBind(lua, registry);
		TransformComponent::CreateLuaTransformBind(lua);
		SpriteComponent::CreateStaticLuaBind(lua);
		AnimationComponent::CreateAnimationLuaBind(lua);
		BoxColliderComponent::CreateBoxColliderLuaBind(lua);
		CircleColliderComponent::CreateLuaCircleColliderBind(lua);
		PhysicsComponent::CreatePhysicsLuaBind(lua, registry.GetRegistry());
		TextComponent::CreateLuaTextBindings(lua);
		RigidBodyComponent::CreateRigidBodyBind(lua);
		LightComponent::CreateLuaLightBind(lua);

	}
	void ScriptingSystem::RegisterLuaFunctions(sol::state& lua, Registry& registry)
	{
		auto runScriptFn = [&](const std::string& path) {
			try {
				lua.safe_script_file(path);
			}
			catch (const sol::error& error) {
				OTTERUS_ERROR("Error loading lua script file: {}", error.what());
				return false;
			}
			return true;
		};
		lua.set_function("O2D_RunScript", runScriptFn);
		lua.set_function("run_script", runScriptFn);

		auto loadScriptTableFn = [&](const sol::table& scriptList) {
			if (!scriptList.valid())
			{
				OTTERUS_ERROR("Failed to load script list: Table is invalid.");
				return;
			}
			for (const auto& [index, script] : scriptList)
			{
				try
				{
					auto result = lua.safe_script_file(script.as<std::string>());
					if (!result.valid())
					{
						sol::error err = result;
						throw err;
					}
				}
				catch (const sol::error& e)
				{
					OTTERUS_ERROR("Failed to load script [{}], Error: {}", script.as<std::string>(), e.what());
					return;
				}
			}
		};
		lua.set_function("O2D_LoadScriptTable", loadScriptTableFn);
		lua.set_function("O2D_load_script_table", loadScriptTableFn);

		auto getTicksFn = [] { return SDL_GetTicks(); };
		lua.set_function("O2D_GetTicks", getTicksFn);
		lua.set_function("get_ticks", getTicksFn);

		auto& assetManager = MAIN_REGISTRY().GetAssetManager();
		auto measureTextFn = [&](const std::string& text, const std::string& fontName) {
			const auto& pFont = assetManager.GetFont(fontName);
			if (!pFont)
			{
				OTTERUS_ERROR("Failed to get font [{}] - Does not exist in asset manager!", fontName);
				return -1.f;
			}

			glm::vec2 position{ 0.f }, temp_pos{ position };
			for (const auto& character : text)
				pFont->GetNextCharPos(character, temp_pos);

			return std::abs((position - temp_pos).x);
		};
		lua.set_function("O2D_MeasureText", measureTextFn);
		lua.set_function("measure_text", measureTextFn);

		auto& engine = CoreEngineData::GetInstance();
		lua.set_function("O2D_DeltaTime", [&] { return engine.GetDeltaTime(); });
		lua.set_function("O2D_WindowWidth", [&] { return engine.WindowWidth(); });
		lua.set_function("O2D_WindowHeight", [&] { return engine.WindowHeight(); });
		lua.set_function("GetDeltaTime", [&] { return engine.GetDeltaTime(); });
		lua.set_function("WindowWidth", [&] { return engine.WindowWidth(); });
		lua.set_function("WindowHeight", [&] { return engine.WindowHeight(); });

		// Physics Enable functions
		lua.set_function("O2D_DisablePhysics", [&] { engine.DisablePhysics(); });
		lua.set_function("O2D_EnablePhysics", [&] { engine.EnablePhysics(); });
		lua.set_function("O2D_IsPhysicsEnabled", [&] { return engine.IsPhysicsEnabled(); });
		lua.set_function("EnablePhysics", [&] { engine.EnablePhysics(); });
		lua.set_function("DisablePhysics", [&] { engine.DisablePhysics(); });
		lua.set_function("IsPhysicsEnabled", [&] { return engine.IsPhysicsEnabled(); });

		// Render Collider Enable functions
		lua.set_function("O2D_DisableCollisionRendering", [&] { engine.DisableColliderRender(); });
		lua.set_function("O2D_EnableCollisionRendering", [&] { engine.EnableColliderRender(); });
		lua.set_function("O2D_CollisionRenderingEnabled", [&] { return engine.RenderCollidersEnabled(); });
		lua.set_function("EnableRenderColliders", [&] { engine.EnableColliderRender(); });
		lua.set_function("DisableRenderColliders", [&] { engine.DisableColliderRender(); });
		lua.set_function("IsRenderCollidersEnabled", [&] { return engine.RenderCollidersEnabled(); });

		lua.new_usertype<otterus_utils::RandomIntGenerator>(
			"RandomInt",
			sol::call_constructor,
			sol::constructors<otterus_utils::RandomIntGenerator(uint32_t, uint32_t), otterus_utils::RandomIntGenerator()>(),
			"get_value", &otterus_utils::RandomIntGenerator::GetValue
		);

		lua.new_usertype<otterus_utils::RandomFloatGenerator>(
			"RandomFloat",
			sol::call_constructor,
			sol::constructors<otterus_utils::RandomFloatGenerator(float, float), otterus_utils::RandomFloatGenerator()>(),
			"get_value", &otterus_utils::RandomFloatGenerator::GetValue
		);
	
	}
}
