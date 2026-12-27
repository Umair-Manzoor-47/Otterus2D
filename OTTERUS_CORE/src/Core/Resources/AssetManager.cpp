#include "AssetManager.h"
#include <Rendering/Essentials/TextureLoader.h>
#include <Rendering/Essentials/ShaderLoader.h>
#include <Rendering/Essentials/DefaultShaders.h>
#include <Rendering/Essentials/FontLoader.h>
#include "fonts/default_font.h"
#include <Logger/Logger.h>

#include "Core/ECS/MainRegistry.h"
#include "OtterusUtilities/OtterusUtilities.h"


namespace otterus_resources {
    bool AssetManager::CreateDefaultFonts()
    {
        if (!AddFontFromMemory("pixel", default_font))
        {
            OTTERUS_ERROR("Failed to add font from memory.");
            return false;
        }
        // TODO: Add more fonts as per need


        return true;
    }

    bool AssetManager::LoadDefaultShaders()
    {
        for (const auto& spec : otterus_rendering::DEFAULT_SHADERS)
        {
            if (!AddShaderFromMemory(spec.name, spec.vertexSource, spec.fragmentSource))
            {
                OTTERUS_ERROR("Failed to add embedded [{}] shader.", spec.name);
                return false;
            }
        }

        return true;
    }

    bool AssetManager::AddTexture(const std::string& textureName, const std::string& texturePath, bool pixelArt, bool tileset)
    {
        if (m_mapTextures.find(textureName) != m_mapTextures.end()) {

            OTTERUS_LOG("Failed to add texture [{0}] -- Texture already exists.", textureName);
            return false;
        }

        auto texture = std::move(otterus_rendering::TextureLoader::Create(texturePath,
            pixelArt ? otterus_rendering::Texture::TextureType::PIXEL : otterus_rendering::Texture::TextureType::BLENDED,
            tileset
            ));

        if (!texture) {

            OTTERUS_LOG("Failed to load texture [{0}] -- At path {1}.", textureName, texturePath);
            return false;
        }

        m_mapTextures.emplace(textureName, std::move(texture));

        return true;
    }

    bool AssetManager::AddTextureFromMemory(const std::string &textureName, const unsigned char *imageData,
        size_t length, bool pixelArt, bool tileset)
    {
        // Check to see if the Texture already exist
        if ( m_mapTextures.contains( textureName ) )
        {
            OTTERUS_ERROR( "AssetManager: Texture [{}] -- Already exists!", textureName );
            return false;
        }

        auto texture = std::move( otterus_rendering::TextureLoader::CreateFromMemory( imageData, length, pixelArt, tileset ) );
        // Load the texture
        if ( !texture )
        {
            OTTERUS_ERROR( "Unable to load texture [{}] from memory!", textureName );
            return false;
        }

        // Insert the texture into the map
        m_mapTextures.emplace( textureName, std::move( texture ) );

        return true;
    }

    bool AssetManager::AddEditorTextureFromMemory(const std::string& textureName, const unsigned char* imageData,
        size_t length, bool pixelArt)
    {
        if (m_mapEditorTextures.contains(textureName))
        {
            OTTERUS_ERROR("AssetManager: Editor texture [{}] -- Already exists!", textureName);
            return false;
        }

        auto texture = std::move(otterus_rendering::TextureLoader::CreateFromMemory(imageData, length, pixelArt, false));
        if (!texture)
        {
            OTTERUS_ERROR("Unable to load editor texture [{}] from memory!", textureName);
            return false;
        }

        texture->SetIsEditorTexture(true);
        m_mapEditorTextures.emplace(textureName, std::move(texture));
        return true;
    }

    std::shared_ptr<otterus_rendering::Texture> AssetManager::GetDefaultTexture()
    {
        if (!m_defaultTexture)
        {
            GLuint texID{ 0 };
            glGenTextures(1, &texID);
            glBindTexture(GL_TEXTURE_2D, texID);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

            uint32_t whitePixel = 0xFFFFFFFF;
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &whitePixel);
            glBindTexture(GL_TEXTURE_2D, 0);

            m_defaultTexture = std::make_shared<otterus_rendering::Texture>(
                texID, 1, 1, otterus_rendering::Texture::TextureType::PIXEL, "default_white", false
            );
        }

        return m_defaultTexture;
    }

    std::shared_ptr<otterus_rendering::Texture> AssetManager::GetTexture( const std::string& textureName )
    {
        if ( textureName == "default" || textureName == "default_white" )
            return GetDefaultTexture();

        auto texItr = m_mapTextures.find( textureName );
        if ( texItr == m_mapTextures.end() )
        {
            OTTERUS_ERROR( "Failed to get texture [{0}] -- Does not exist!", textureName );
            return nullptr;
        }

        return texItr->second;
    }

    std::shared_ptr<otterus_rendering::Texture> AssetManager::GetEditorTexture( const std::string& textureName )
    {
        auto texItr = m_mapEditorTextures.find( textureName );
        if ( texItr == m_mapEditorTextures.end() )
        {
            OTTERUS_ERROR( "Failed to get editor texture [{0}] -- Does not exist!", textureName );
            return nullptr;
        }

        return texItr->second;
    }

    bool AssetManager::AddShader(const std::string& shaderName, const std::string& vertexPath, const std::string& fragmentPath)
    {
        if (m_mapShaders.find(shaderName) != m_mapShaders.end()) {

            OTTERUS_LOG("Failed to add shader [{0}] -- Shader already exists.", shaderName);
            return false;
        }

        auto shader = std::move(otterus_rendering::ShaderLoader::Create(vertexPath, fragmentPath));

        if (!shader) {

            OTTERUS_LOG("Failed to load shader [{0}] -- At vertex path {1} and fragment path {2}.", 
                shaderName, vertexPath, fragmentPath);
            return false;
        }

        m_mapShaders.emplace(shaderName, std::move(shader));

        return true;
    }

    bool AssetManager::AddShaderFromMemory(const std::string& shaderName, const char* vertexSource, const char* fragmentSource)
    {
        if (m_mapShaders.contains(shaderName))
        {
            OTTERUS_LOG("Failed to add shader [{0}] -- Shader already exists.", shaderName);
            return false;
        }

        auto shader = otterus_rendering::ShaderLoader::CreateFromMemory(vertexSource, fragmentSource);
        if (!shader)
        {
            OTTERUS_ERROR("Failed to compile embedded shader [{0}].", shaderName);
            return false;
        }

        m_mapShaders.emplace(shaderName, std::move(shader));
        return true;
    }

    std::shared_ptr<otterus_rendering::Shader> AssetManager::GetShader(const std::string& shaderName)
    {
        auto shaderItr = m_mapShaders.find(shaderName);
        if (shaderItr == m_mapShaders.end()) {

            OTTERUS_ERROR("Failed to get shader [{0}] -- Does not exist.", shaderName);
            return nullptr;
        }

        return shaderItr->second;
    }
    bool AssetManager::AddMusic(const std::string& musicName, const std::string& filePath)
    {
        if (m_mapMusic.find(musicName) != m_mapMusic.end()) {

            OTTERUS_LOG("Failed to add music [{0}] -- Music already exists.", musicName);
            return false;
        }

        Mix_Music* music = Mix_LoadMUS(filePath.c_str());
        if (!music) {
            std::string error{ Mix_GetError() };
            OTTERUS_LOG("Failed to add music [{0}] -- Mix_error {1}.", musicName, error);
            return false;
        }

        otterus_sounds::SoundParams params{
            .name = musicName,
            .filename = filePath,
            .duration = Mix_MusicDuration(music),
        };

        auto musicPtr = std::make_shared<otterus_sounds::Music>(params, MusicPtr{ music });

        if (!musicPtr) {
            OTTERUS_LOG("Failed to create music pointer for [{0}]", musicName);
            return false;
        }

        m_mapMusic.emplace(musicName, std::move(musicPtr));

        return true;
    }
    std::shared_ptr<otterus_sounds::Music> AssetManager::GetMusic(const std::string& musicName)
    {
        auto musicItr = m_mapMusic.find(musicName);
        if (musicItr == m_mapMusic.end()) {

            OTTERUS_ERROR("Failed to get music [{0}] -- Does not exist.", musicName);
            return nullptr;
        }

        return musicItr->second;
    }

    bool AssetManager::AddSoundFX(const std::string& soundFXName, const std::string& filePath)
    {
        if (m_mapSoundFX.find(soundFXName) != m_mapSoundFX.end()) {

            OTTERUS_LOG("Failed to add SoundFX [{0}] -- SoundFX already exists.", soundFXName);
            return false;
        }

        Mix_Chunk* chunk = Mix_LoadWAV(filePath.c_str());
        if (!chunk) {
            std::string error{ Mix_GetError() };
            OTTERUS_LOG("Failed to add soundFX [{0}] -- Mix_error {1}.", soundFXName, error);
            return false;
        }

        otterus_sounds::SoundParams params{
            .name = soundFXName,
            .filename = filePath,
            .duration = chunk->alen/179.4,
        };

        auto soundFXPtr = std::make_shared<otterus_sounds::SoundFX>(params, SoundFxPtr{ chunk });

        if (!soundFXPtr) {
            OTTERUS_LOG("Failed to create soundFX pointer for [{0}]", soundFXName);
            return false;
        }

        m_mapSoundFX.emplace(soundFXName, std::move(soundFXPtr));

        return true;
    }

    std::shared_ptr<otterus_sounds::SoundFX> AssetManager::GetSoundFX(const std::string& soundFXName)
    {
        auto soundFXItr = m_mapSoundFX.find(soundFXName);
        if (soundFXItr == m_mapSoundFX.end()) {

            OTTERUS_ERROR("Failed to get soundFX [{0}] -- Does not exist.", soundFXName);
            return nullptr;
        }

        return soundFXItr->second;
    }

    bool AssetManager::AddFont(const std::string& fontName, const std::string& fontPath, float fontSize)
    {
        if (m_mapFonts.contains(fontName)) {

            OTTERUS_LOG("Failed to add Font [{0}] -- Font already exists.", fontName);
            return false;
        }
        auto font = std::move(otterus_rendering::FontLoader::Create(fontPath, fontSize));

        if (!font) {

            OTTERUS_LOG("Failed to load font [{0}] -- At path {1}.",
                fontName, fontPath);
            return false;
        }

        m_mapFonts.emplace(fontName, std::move(font));

        return true;
    }

    bool AssetManager::AddFontFromMemory(const std::string& fontName, unsigned char* fontData, float fontSize)
    {
        if (m_mapFonts.contains(fontName)) {

            OTTERUS_LOG("Failed to add Font [{0}] -- Font already exists.", fontName);
            return false;
        }
        auto font = std::move(otterus_rendering::FontLoader::CreateFromMemory(fontData, fontSize));

        if (!font) {

            OTTERUS_LOG("Failed to load font [{0}] from memory.", fontName);
            return false;
        }

        m_mapFonts.emplace(fontName, std::move(font));

        return true;
    }

    std::shared_ptr<otterus_rendering::Font> AssetManager::GetFont(const std::string& fontName)
    {
        auto fontItr = m_mapFonts.find(fontName);
        if (fontItr == m_mapFonts.end()) {

            OTTERUS_ERROR("Failed to get font [{0}] -- Does not exist.", fontName);
            return nullptr;
        }

        return fontItr->second;
    }


    std::vector<std::string> AssetManager::GetAssetKeyNames(otterus_utils::AssetType AssetType) {
        switch ( AssetType )
        {
            case otterus_utils::AssetType::TEXTURE:
                return otterus_utils::GetKeys( m_mapTextures );
            case otterus_utils::AssetType::FONT: return otterus_utils::GetKeys( m_mapFonts );
            case otterus_utils::AssetType::SOUNDFX: return otterus_utils::GetKeys( m_mapSoundFX );
            case otterus_utils::AssetType::MUSIC: return otterus_utils::GetKeys( m_mapMusic );
            default: OTTERUS_ASSERT( false && "Cannot get this type!" );
        }

        return std::vector<std::string>{};
    }

    bool AssetManager::ChangeAssetName(const std::string &oldName, const std::string &newName,
        otterus_utils::AssetType assetType) {

        switch ( assetType )
        {
            case otterus_utils::AssetType::TEXTURE: return otterus_utils::KeyChange( m_mapTextures, oldName, newName );
            case otterus_utils::AssetType::FONT: return otterus_utils::KeyChange( m_mapFonts, oldName, newName );
            case otterus_utils::AssetType::SOUNDFX: return otterus_utils::KeyChange( m_mapSoundFX, oldName, newName );
            case otterus_utils::AssetType::MUSIC: return otterus_utils::KeyChange( m_mapMusic, oldName, newName );
            default: OTTERUS_ASSERT( false && "Cannot get this type!" );
        }


        return false;
    }

    bool AssetManager::HasAsset(const std::string &assetID, otterus_utils::AssetType assetType) const {
        switch ( assetType )
        {
            case otterus_utils::AssetType::TEXTURE: return m_mapTextures.contains( assetID );
            case otterus_utils::AssetType::FONT: return m_mapFonts.contains( assetID );
            case otterus_utils::AssetType::SOUNDFX: return m_mapSoundFX.contains( assetID );
            case otterus_utils::AssetType::MUSIC: return m_mapMusic.contains( assetID );
            default: OTTERUS_ASSERT( false && "Cannot get this type!" );
        }

        return false;
    }

    bool AssetManager::DeleteTexture( const std::string& textureName )
    {
        if ( textureName == "default" || textureName == "default_white" )
        {
            OTTERUS_ERROR( "Cannot delete default texture [{}]!", textureName );
            return false;
        }

        auto itr = m_mapTextures.find( textureName );
        if ( itr == m_mapTextures.end() )
        {
            OTTERUS_ERROR( "Failed to delete texture [{}] -- Does not exist.", textureName );
            return false;
        }

        m_mapTextures.erase( itr );
        return true;
    }

    bool AssetManager::DeleteFont( const std::string& fontName )
    {
        if ( fontName == "pixel" )
        {
            OTTERUS_ERROR( "Cannot delete default font [{}]!", fontName );
            return false;
        }

        auto itr = m_mapFonts.find( fontName );
        if ( itr == m_mapFonts.end() )
        {
            OTTERUS_ERROR( "Failed to delete font [{}] -- Does not exist.", fontName );
            return false;
        }

        m_mapFonts.erase( itr );
        return true;
    }

    bool AssetManager::DeleteMusic( const std::string& musicName )
    {
        auto itr = m_mapMusic.find( musicName );
        if ( itr == m_mapMusic.end() )
        {
            OTTERUS_ERROR( "Failed to delete music [{}] -- Does not exist.", musicName );
            return false;
        }

        m_mapMusic.erase( itr );
        return true;
    }

    bool AssetManager::DeleteSoundFX( const std::string& soundFXName )
    {
        auto itr = m_mapSoundFX.find( soundFXName );
        if ( itr == m_mapSoundFX.end() )
        {
            OTTERUS_ERROR( "Failed to delete soundFX [{}] -- Does not exist.", soundFXName );
            return false;
        }

        m_mapSoundFX.erase( itr );
        return true;
    }

    bool AssetManager::DeleteAsset( const std::string& assetName, otterus_utils::AssetType assetType )
    {
        switch ( assetType )
        {
            case otterus_utils::AssetType::TEXTURE: return DeleteTexture( assetName );
            case otterus_utils::AssetType::FONT: return DeleteFont( assetName );
            case otterus_utils::AssetType::SOUNDFX: return DeleteSoundFX( assetName );
            case otterus_utils::AssetType::MUSIC: return DeleteMusic( assetName );
            default:
                OTTERUS_ASSERT( false && "Cannot delete this asset type!" );
                return false;
        }

        return false;
    }

    void AssetManager::CreateLuaAssetManager(sol::state& lua) {
        auto& assetManager = MAIN_REGISTRY().GetAssetManager();

        lua.new_enum<otterus_utils::AssetType>(
            "AssetType", {
                { "TEXTURE", otterus_utils::AssetType::TEXTURE },
                { "FONT",    otterus_utils::AssetType::FONT },
                { "SOUNDFX", otterus_utils::AssetType::SOUNDFX },
                { "MUSIC",   otterus_utils::AssetType::MUSIC },
                { "SCENE",   otterus_utils::AssetType::SCENE },
                { "NO_TYPE", otterus_utils::AssetType::NO_TYPE }
            }
        );

        lua.new_usertype<AssetManager>(
            "AssetManager",
            sol::no_constructor,
            "add_texture", sol::overload(
                [&](const std::string& assetName, const std::string& filepath, bool pixel_art) {
                    return assetManager.AddTexture(assetName, filepath, pixel_art);
                },
                [&](const std::string& assetName, const std::string& filepath, bool pixel_art, bool tileset = false){
                    return assetManager.AddTexture(assetName, filepath, pixel_art, tileset);
                }
            ),
            "add_music", [&](const std::string& musicName, const std::string& filepath){
                return assetManager.AddMusic(musicName, filepath);
            },
            "add_sound", [&](const std::string& soundFXName, const std::string& filepath) {
                return assetManager.AddSoundFX(soundFXName, filepath);
            },
            "add_font", [&](const std::string& fontName, const std::string& fontPath, float fontSize) {
                return assetManager.AddFont(fontName, fontPath, fontSize);
            },
            "has_asset", [&](const std::string& assetID, otterus_utils::AssetType assetType) {
                return assetManager.HasAsset(assetID, assetType);
            }
        );
    }
}
