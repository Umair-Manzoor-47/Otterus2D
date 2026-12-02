#pragma once
#include "Registry.h"
#include <sol/sol.hpp>

namespace otterus_core::ECS {

	class Entity
	{
	private:
		Registry& m_registry;
		entt::entity m_entity;
		std::string m_name, m_group;

	public:
		Entity(Registry& registry);
		Entity(Registry& registry, const std::string name = "", const std::string group = "");
		Entity& operator=(const Entity& other)
		{
			this->m_entity = other.m_entity;
			this->m_name = other.m_name;
			this->m_group = other.m_group;

			return *this;
		}
		~Entity() =  default;

		Entity(Registry& registry, const entt::entity& entity);

		inline const std::string& GetName() const { return m_name; }
		inline const std::string& GetGroup() const { return m_group; }


		inline std::uint32_t Kill() { return m_registry.GetRegistry().destroy(m_entity); };

		inline entt::entity& GetEntity() { return m_entity; }
		inline entt::registry& GetRegistry() { return m_registry.GetRegistry(); }

		static void CreateLuaEntityBind(sol::state& lua, Registry& registry);

		template <typename TComponent>
		static void RegisterMetaComponent();

		template <typename TComponent, typename ...Args>
		TComponent& AddComponent(Args&& ...args);

		template <typename TComponent, typename ...Args>
		TComponent& ReplaceComponent(Args&& ...args);

		template <typename TComponent>
		TComponent& GetComponent();

		template <typename TComponent>
		TComponent* TryGetComponent();

		template <typename TComponent>
		bool HasComponent();

		template <typename TComponent>
		auto RemoveComponent();
	};

	template <typename TComponent>
	auto add_component(Entity& entity, const sol::table& comp, sol::this_state s);

	template <typename TComponent>
	auto add_component_default(Entity& entity);

	template <typename TComponent>
	auto get_component(Entity& entity, sol::this_state s);

	template <typename TComponent>
	bool has_component(Entity& entity);

	template <typename TComponent>
	auto remove_component(Entity& entity);

	template <typename TComponent>
	auto copy_component(Entity& source, Entity& destination);
}

#include "Entity.inl"