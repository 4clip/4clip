# fourclip_plugin_packages: pacotes .4clipplugin (zip seguro, manifesto, hash do conteúdo, assinatura
# ed25519 da loja, instalação lado a lado). Sem QObject nem rede: só Qt Core, OpenSSL e zlib.
# Ver docs/plugins/SISTEMA-DE-PLUGINS.md, "Pacote .4clipplugin".
add_library(fourclip_plugin_packages STATIC
    Ed25519Signer.cpp Ed25519Signer.h
    Ed25519Verifier.cpp Ed25519Verifier.h
    InstallRecord.cpp InstallRecord.h
    InstalledPlugins.cpp InstalledPlugins.h
    OpenSslHandles.h
    PackageBuilder.cpp PackageBuilder.h
    PackageDigest.cpp PackageDigest.h
    PackageExtractor.cpp PackageExtractor.h
    PackageInstaller.cpp PackageInstaller.h
    PackageManifest.cpp PackageManifest.h
    PackageManifestParser.cpp PackageManifestParser.h
    PackageNames.cpp PackageNames.h
    PackageSignature.cpp PackageSignature.h
    PackageText.h
    PackagesLogging.cpp PackagesLogging.h
    PluginPackage.cpp PluginPackage.h
    PluginPlatform.cpp PluginPlatform.h
    SignatureStatus.cpp SignatureStatus.h
    SignatureVerifier.h
    TrustedKeys.cpp TrustedKeys.h
    ZipCentralDirectory.cpp ZipCentralDirectory.h
    ZipCodec.cpp ZipCodec.h
    ZipEntry.h
    ZipEntryName.cpp ZipEntryName.h
    ZipFormat.h
    ZipReader.cpp ZipReader.h
    ZipWriter.cpp ZipWriter.h
)
target_include_directories(fourclip_plugin_packages PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fourclip_plugin_packages
    PUBLIC fourclip_plugin_api Qt6::Core
    PRIVATE OpenSSL::Crypto ZLIB::ZLIB)
fourclip_set_compiler_options(fourclip_plugin_packages)

# Ferramenta de linha de comando que monta (e assina) pacotes: fourclip-plugin-pack.
add_subdirectory(${PROJECT_SOURCE_DIR}/tools/pluginpack ${CMAKE_BINARY_DIR}/tools/pluginpack)
