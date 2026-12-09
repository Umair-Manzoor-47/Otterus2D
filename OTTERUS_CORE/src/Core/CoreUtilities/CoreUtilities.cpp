#include "CoreUtilities.h"
#include "Core/ECS/Components/AllComponents.h"

namespace otterus_core
{
    bool EntityInView( const ECS::TransformComponent& transform, float width, float height,
                                     const otterus_rendering::Camera2D& camera )
    {
        if ( camera.GetWidth() <= 0 || camera.GetHeight() <= 0 )
            return true;
        // Convert screen corners (0,0) and (width, height) to world coordinates
        const glm::vec2 camTopLeft = camera.ScreenCoordToWorld( glm::vec2{ 0.f, 0.f } );
        const glm::vec2 camBottomRight = camera.ScreenCoordToWorld( glm::vec2{
            static_cast<float>( camera.GetWidth() ),
            static_cast<float>( camera.GetHeight() )
        } );
        const float minX = std::min( camTopLeft.x, camBottomRight.x );
        const float maxX = std::max( camTopLeft.x, camBottomRight.x );
        const float minY = std::min( camTopLeft.y, camBottomRight.y );
        const float maxY = std::max( camTopLeft.y, camBottomRight.y );
        const float spriteWidth  = std::abs( width  * transform.scale.x );
        const float spriteHeight = std::abs( height * transform.scale.y );
        // Standard AABB overlap check
        if ( ( transform.position.x + spriteWidth <= minX ) ||
             ( transform.position.x >= maxX ) ||
             ( transform.position.y + spriteHeight <= minY ) ||
             ( transform.position.y >= maxY ) )
        {
            return false; // Outside camera view
        }
        return true; // Inside camera view
    }

    glm::mat4 RSTModel( const ECS::TransformComponent& transform, float width, float height )
    {
        glm::mat4 model{ 1.f };
        if ( transform.rotation > 0.f || transform.rotation < 0.f || transform.scale.x > 1.f || transform.scale.x < 1.f ||
             transform.scale.y > 1.f || transform.scale.y < 1.f )
        {
            model = glm::translate( model, glm::vec3{ transform.position, 0.f } );
            model = glm::translate(
                model, glm::vec3{ ( width * transform.scale.x ) * 0.5f, ( height * transform.scale.y ) * 0.5f, 0.f } );
            model = glm::rotate( model, glm::radians( transform.rotation ), glm::vec3{ 0.f, 0.f, 1.f } );
            model = glm::translate(
                model, glm::vec3{ ( width * transform.scale.x ) * -0.5f, ( height * transform.scale.y ) * -0.5f, 0.f } );
            model = glm::scale( model, glm::vec3{ transform.scale, 1.0f } );
            model = glm::translate( model, glm::vec3{ -transform.position, 0.f } );
        }

        return model;
    }

    void GenerateUVs( ECS::SpriteComponent& sprite, int textureWidth, int textureHeight )
    {
        if ( textureWidth <= 0 || textureHeight <= 0 )
            return;

        const float u = sprite.start_x * ( sprite.width / static_cast<float>( textureWidth ) );
        const float v = sprite.start_y * ( sprite.height / static_cast<float>( textureHeight ) );
        GenerateUVsExt( sprite, textureWidth, textureHeight, u, v );
    }

    void GenerateUVsExt( ECS::SpriteComponent& sprite, int textureWidth, int textureHeight, float u, float v )
    {
        if ( textureWidth <= 0 || textureHeight <= 0 )
            return;

        sprite.uvs.uv_width = sprite.width / static_cast<float>( textureWidth );
        sprite.uvs.uv_height = sprite.height / static_cast<float>( textureHeight );
        sprite.uvs.u = u;
        sprite.uvs.v = v;
    }
}
