plugins {
    id("com.android.application")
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

    // The game itself is built by the CMake project at the repository root.
    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.24.0+"
        }
    }

    sourceSets["main"].assets.srcDir("../../assets")
}
