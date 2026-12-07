#include "Registry.h"

namespace otterus_core::ECS {

	template<typename TContext>
	inline TContext Registry::AddToContext(TContext context)
	{
		return m_registry->ctx().emplace<TContext>(context);
	}

	template<typename TContext>
	inline TContext& Registry::GetContext()
	{
		return m_registry->ctx().get<TContext>();
	}

	template<typename TContext>
	inline bool Registry::HasContext() const
	{
		return m_registry->ctx().contains<TContext>();
	}

	template <typename TContext>
	bool Registry::RemoveContext()
	{
		return m_registry->ctx().erase<TContext>();
	}

	template<typename TComponent>
	entt::runtime_view& add_component_to_view(Registry* registry, entt::runtime_view& view)
	{
		return view.iterate(registry->GetRegistry().storage<TComponent>());
	}

	template<typename TComponent>
	entt::runtime_view& exclude_component_from_view(Registry* registry, entt::runtime_view& view)
	{
		return view.exclude(registry->GetRegistry().storage<TComponent>());
	}

	template<typename TComponent>
	inline void Registry::RegisterMetaComponent()
	{
		using namespace entt::literals;
		entt::meta_factory<TComponent>{}
			.type(entt::type_hash<TComponent>::value())
			.template func<&add_component_to_view<TComponent>>("add_component_to_view"_hs)
			.template func<&exclude_component_from_view<TComponent>>("exclude_component_from_view"_hs);
	}
}