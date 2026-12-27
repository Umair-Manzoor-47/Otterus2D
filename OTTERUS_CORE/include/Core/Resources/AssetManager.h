#pragma once

#include <map>
#include <memory>
#include <string>


#include <Rendering/Essentials/Shader.h>
#include <Rendering/Essentials/Texture.h>
#include <Rendering/Essentials/Font.h>
#include <Sounds/Essentials/Music.h>
#include <Sounds/Essentials/SoundFX.h>
#include <sol/sol.hpp>

namespace otterus_utils{ enum class AssetType; }

namespace otterus_resources {
	class AssetManager
	{
	private:
		std::map<std::string, std::shared_ptr<otterus_rendering::Texture>> m_mapTextures;
		std::map<std::string, std::shared_ptr<otterus_rendering::Texture>> m_mapEditorTextures;
		std::map<std::string, std::shared_ptr<otterus_rendering::Shader>> m_mapShaders;
		std::map<std::string, std::shared_ptr<otterus_rendering::Font>> m_mapFonts;
		std::map<std::string, std::shared_ptr<otterus_sounds::Music>> m_mapMusic;
		std::map<std::string, std::shared_ptr<otterus_sounds::SoundFX>> m_mapSoundFX;
		std::shared_ptr<otterus_rendering::Texture> m_defaultTexture{ nullptr };

	public:
		AssetManager() = default;
		~AssetManager() = default;

		bool CreateDefaultFonts();
		bool LoadDefaultShaders();

		bool AddTexture(const std::string & textureName, const std::string & texturePath, bool pixelArt, bool tileset = false);
		bool AddTextureFromMemory( const std::string& textureName, const unsigned char* imageData, size_t length,
										 bool pixelArt = true, bool tileset = false );
		bool AddEditorTextureFromMemory( const std::string& textureName, const unsigned char* imageData, size_t length,
										 bool pixelArt = true );
		std::shared_ptr<otterus_rendering::Texture> GetTexture( const std::string& textureName );
		std::shared_ptr<otterus_rendering::Texture> GetEditorTexture( const std::string& textureName );
		std::shared_ptr<otterus_rendering::Texture> GetDefaultTexture();
		bool DeleteTexture( const std::string& textureName );

		bool AddShader(const std::string & shaderName, const std::string & vertexPath, const std::string & fragmentPath);
		bool AddShaderFromMemory(const std::string& shaderName, const char* vertexSource, const char* fragmentSource);
		std::shared_ptr<otterus_rendering::Shader> GetShader(const std::string& shaderName);

		bool AddFont(const std::string& fontName, const std::string& fontPath, float fontSize = 32.f);
		bool AddFontFromMemory(const std::string& fontName, unsigned char* fontData, float fontSize = 32.f);
		std::shared_ptr<otterus_rendering::Font> GetFont(const std::string& fontName);
		bool DeleteFont( const std::string& fontName );

		bool AddMusic(const std::string& musicName, const std::string& filePath);
		std::shared_ptr<otterus_sounds::Music> GetMusic(const std::string& musicName);
		bool DeleteMusic( const std::string& musicName );

		bool AddSoundFX(const std::string& soundFXName, const std::string& filePath);
		std::shared_ptr<otterus_sounds::SoundFX> GetSoundFX(const std::string& soundFXName);
		bool DeleteSoundFX( const std::string& soundFXName );

		inline const std::map<std::string, std::shared_ptr<otterus_rendering::Texture>>& GetAllTextures()
		const { return m_mapTextures; }

		std::vector<std::string> GetAssetKeyNames(otterus_utils::AssetType AssetType);

		bool ChangeAssetName( const std::string& oldName, const std::string& newName, otterus_utils::AssetType assetType );
		bool HasAsset( const std::string& assetID, otterus_utils::AssetType assetType ) const;
		bool DeleteAsset( const std::string& assetName, otterus_utils::AssetType assetType );
		inline bool RemoveAsset( const std::string& assetName, otterus_utils::AssetType assetType ) { return DeleteAsset( assetName, assetType ); }

		static void CreateLuaAssetManager(sol::state& lua);
	};


}