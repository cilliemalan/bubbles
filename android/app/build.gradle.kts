import java.util.Properties

plugins {
    id("com.android.application")
}

// The release signing key is kept outside the repository. This file names it:
//   storeFile=/path/to/keystore.jks
//   storePassword=...
//   keyAlias=...
//   keyPassword=...
// Without the file, release builds come out unsigned.
val keystoreFile = file(
    System.getenv("BUBBLES_KEYSTORE_PROPERTIES")
        ?: "${System.getProperty("user.home")}/.android/bubbles-release.properties"
)
val keystore = Properties().apply {
    if (keystoreFile.exists()) keystoreFile.inputStream().use { load(it) }
}

android {
    namespace = "io.github.cilliemalan.bubbles"
    compileSdk = 35
    ndkVersion = "28.2.13676358"

    defaultConfig {
        applicationId = "io.github.cilliemalan.bubbles"
        minSdk = 26
        targetSdk = 35
        versionCode = 1
        versionName = "1.0"

        ndk {
            // Phones and tablets, and the emulator on a PC.
            abiFilters += listOf("arm64-v8a", "x86_64")
        }
        externalNativeBuild {
            cmake {
                arguments += "-DANDROID_STL=c++_static"
                targets += "bubbles"
            }
        }
    }

    if (keystoreFile.exists()) {
        signingConfigs {
            create("release") {
                storeFile = file(keystore.getProperty("storeFile"))
                storePassword = keystore.getProperty("storePassword")
                keyAlias = keystore.getProperty("keyAlias")
                keyPassword = keystore.getProperty("keyPassword")
            }
        }
        buildTypes {
            getByName("release") {
                signingConfig = signingConfigs.getByName("release")
            }
        }
    }

    // The game itself is built by the CMake project at the repository root.
    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.24.0+"
        }
    }

    sourceSets["main"].assets.srcDir("../../assets")
}
